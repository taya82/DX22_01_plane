//インクルード=================================================
#include "DesertRenderer.h"

#include <algorithm>
#include <bit>
#include <cmath>

#include "Rigidbody.h"
#include "SandDustRenderer.h"
#include "Suspension.h"
#include "Transform.h"
#include "WheelCollider.h"
#include "engine/BufferWriter.h"
#include "engine/system/render/Device.h"
#include "engine/utility/Timer.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="owner">地形を所有するゲームオブジェクト</param>
        DesertRenderer::DesertRenderer(Game::Object::GameObject& owner) :
            MeshRenderer(owner),
            m_previous {},
            m_treadPhase {},
            m_dustRemainder {},
            m_time(0.0),
            m_capacity(0),
            m_directoryDirty(true)
        {}

        /// <summary>
        /// 接地判定と砂埃の発生に使用するコンポーネントを取得する
        /// </summary>
        void DesertRenderer::OnAwake()
        {
            MeshRenderer::OnAwake();

            m_pRigidbody        = m_owner->FindComponent<Rigidbody>();
            m_pSandDustRenderer = m_owner->FindComponent<SandDustRenderer>();
        }

        /// <summary>
        /// 物理更新に合わせて、タイヤ跡の経過時間を進める
        /// </summary>
        void DesertRenderer::FixedUpdate()
        {
            MeshRenderer::FixedUpdate();
            m_time += Utility::Timer::FIXED_DELTA_TIME;

            // 長時間走行しても記録時刻の精度を保てるよう、現在時刻と各区画の記録時刻を一緒に巻き戻す。
            constexpr float epoch = 2048.0f;
            if (m_time >= 2.0f * epoch)
            {
                m_time -= epoch;
                for (auto& [key, tile] : m_tiles)
                {
                    tile.lastContact -= epoch;

                    // 深さを表す下位8ビットを保ったまま時刻を更新し、古い時間帯の跡は消す。
                    for (auto& pixel : tile.pixels)
                    {
                        const float stamp = std::bit_cast<float>(pixel & 0xffffff00u) - epoch;
                        pixel = stamp > 0
                                  ? (std::bit_cast<std::uint32_t>(stamp) & 0xffffff00u) | (pixel & 255u)
                                  : 0u;
                    }

                    // 区画内の時刻をすべて書き換えたので、次回は区画全体を転送する。
                    tile.dirty = D3D11_BOX {0, 0, 0, TILE_SIZE, TILE_SIZE, 1};
                }
            }
        }

        /// <summary>
        /// タイヤ跡の描画資源を設定して地形を描画する
        /// </summary>
        void DesertRenderer::Draw()
        {
            const bool ready = Upload();

            // 区画数がゼロなら、地形シェーダーはタイヤ跡の検索を省略する。
            const DSMath::Vector4 layout(1.0f / METRES_PER_PIXEL, TILE_SIZE, ready ? float(m_tiles.size()) : 0.0f, 0);
            const DSMath::Vector4 timing(float(m_time), FADE_START, LIFETIME, TREAD_PITCH);
            const std::array<DSMath::Vector4, 2> mapping {layout, timing};
            Graphics::Resources::BufferWriter::WriteBuffer("TireTrackBuffer", mapping);

            // 地形シェーダーのスロット2に跡の配列、スロット3に区画の索引を渡す。
            ID3D11ShaderResourceView* views[] {m_view.Get(), m_directory.Get()};
            const auto context = System::Render::GetDeviceContext();
            context->PSSetShaderResources(2, 2, views);

            MeshRenderer::Draw();

            // 後続の描画に地形専用の設定を持ち越さないよう、使用したスロットを空ける。
            ID3D11ShaderResourceView* empty[2] {};
            context->PSSetShaderResources(2, 2, empty);
        }

        /// <summary>
        /// 地形に接地している車輪の位置を記録する
        /// </summary>
        /// <param name="car">接地状態を参照する車両</param>
        /// <param name="beginRun">新しい走行の開始時に前回の接地点を破棄するか</param>
        void DesertRenderer::RecordContacts(const Game::Object::Car& car, bool beginRun)
        {
            if (beginRun)
            {
                m_previous.fill(std::nullopt);
            }

            if (!m_pRigidbody || m_pRigidbody->IsPendingDestroy())
            {
                m_previous.fill(std::nullopt);
                return;
            }

            const auto actor        = m_pRigidbody->GetActorHandle().GetActor();
            const auto transform    = car.GetTransform();
            const auto bodyRotation = transform->GetRotationQuaternion();
            const auto forward      = transform->GetForward();
            const DSMath::Vector2 heading(forward.x, forward.z);

            const bool emitDust  = m_pSandDustRenderer && !m_pSandDustRenderer->IsPendingDestroy() && m_pSandDustRenderer->IsActiveInHierarchy();
            const float speed    = car.CalculatePlanarSpeedMps();
            const float strength = std::clamp((speed - DUST_START_SPEED) / (DUST_FULL_SPEED - DUST_START_SPEED), 0.0f, 1.0f);
            const float dustStep = DUST_MAX_RATE * strength * Utility::Timer::FIXED_DELTA_TIME;

            const auto& suspensions = car.GetSuspensions();
            for (std::size_t i = 0; i < suspensions.size(); ++i)
            {
                const auto& suspension = suspensions[i];
                const auto& contact    = suspension->GetState();
                auto& previous         = m_previous[i];

                // 空中や別の物体を通った区間では、次の接地点まで線を引かない。
                if (!actor || !contact.grounded || contact.groundActor.GetActor() != actor)
                {
                    previous.reset();
                    continue;
                }

                // 接地判定はタイヤの端に当たることがあるため、車輪中心を接地面に投影し、
                // その位置をタイヤ跡の中心とする。
                const auto collider = suspension->GetCollider();
                const auto centre = DSMath::Vector3::Transform(collider->GetLocalMatrix().Translation(), bodyRotation)
                                  + transform->GetPosition();
                const auto offset   = centre - contact.hitPosition;
                const auto treadCentre = centre - contact.hitNormal * offset.Dot(contact.hitNormal);
                const DSMath::Vector2 point(treadCentre.x, treadCentre.z);

                // 連続して接地した2点を結ぶ。着地直後は次の更新に備えて始点だけを記録する。
                if (previous)
                {
                    const float travelSign = (point - *previous).Dot(heading) < 0.0f ? -1.0f : 1.0f;
                    Stamp(*previous, point, collider->GetWidth(), travelSign, m_treadPhase[i]);

                    if (emitDust && dustStep > 0.0f)
                    {
                        // 固定更新をまたいで端数を残し、低速でも速度に応じた間隔で発生させる。
                        m_dustRemainder[i] += dustStep;
                        if (m_dustRemainder[i] >= 1.0f)
                        {
                            m_dustRemainder[i] -= 1.0f;
                            const auto motion = point - *previous;
                            m_pSandDustRenderer->Emit(treadCentre, contact.hitNormal, DSMath::Vector3(motion.x, 0.0f, motion.y), strength);
                        }
                    }
                }
                else
                {
                    m_treadPhase[i] = 0.0f;

                    // 接地し直したときは前の区間の端数を捨て、各輪の発生タイミングをずらす。
                    m_dustRemainder[i] = static_cast<float>(i) / Game::Object::Car::WHEEL_COUNT;
                }

                previous = point;
            }
        }

        /// <summary>
        /// 2つの接地点の間にタイヤ幅の帯を描き、通過した区画の押し跡を更新する内部関数
        /// </summary>
        /// <param name="from">直前の接地点のワールドＸＺ座標</param>
        /// <param name="to">現在の接地点のワールドＸＺ座標</param>
        /// <param name="width">タイヤの全幅（メートル）</param>
        /// <param name="travelSign">前進は正、後退は負</param>
        /// <param name="phase">前回の模様の位相。今回の終点に合わせて更新する</param>
        void DesertRenderer::Stamp(DSMath::Vector2 from, DSMath::Vector2 to, float width, float travelSign, float& phase)
        {
            // 前進と後退で位相の進む向きを変え、接地点をまたいで模様をつなぐ。
            const DSMath::Vector2 motion = to - from;
            const float length           = motion.Length();
            if (length < 0.00001f)
            {
                return;
            }

            const DSMath::Vector2 along = motion * (travelSign / length);
            const DSMath::Vector2 across(-along.y, along.x);
            const float startPhase = phase;
            phase                  = std::remainder(phase + travelSign * length / TREAD_PITCH, 1.0f);

            // ここからはテクセル単位で計算する。タイヤ半幅の外側に半テクセルのぼかし幅を持たせる。
            from /= METRES_PER_PIXEL;
            to /= METRES_PER_PIXEL;
            const float radius = width * 0.5f / METRES_PER_PIXEL;
            const float edge   = radius + 0.5f;

            const int left   = int(std::floor((std::min)(from.x, to.x) - edge));
            const int top    = int(std::floor((std::min)(from.y, to.y) - edge));
            const int right  = int(std::ceil((std::max)(from.x, to.x) + edge));
            const int bottom = int(std::ceil((std::max)(from.y, to.y) + edge));

            // 負の座標でも正しい区画に入るよう、小数部を負の方向へ切り下げる。
            const auto tileOf = [](int p)
            {
                return int(std::floor(double(p) / TILE_SIZE));
            };

            // 上位24ビットに記録時刻、下位8ビットに押し跡の深さを格納する。
            const auto timeBits = std::bit_cast<std::uint32_t>(float(m_time)) & 0xffffff00u;

            // 前後の接地点を結ぶ線分から各テクセルの中心までの距離で、タイヤが覆う割合を求める。
            const DSMath::Vector2 segment = to - from;
            const float lengthSq          = segment.LengthSquared();

            for (int tz = tileOf(top); tz <= tileOf(bottom - 1); ++tz)
            {
                for (int tx = tileOf(left); tx <= tileOf(right - 1); ++tx)
                {
                    // 帯の外接矩形をこの区画の境界で切り、重なる部分だけを走査する。
                    const int ox = tx * TILE_SIZE, oz = tz * TILE_SIZE;
                    const int x0 = (std::max)(ox, left), x1 = (std::min)(ox + TILE_SIZE, right);
                    const int z0 = (std::max)(oz, top), z1 = (std::min)(oz + TILE_SIZE, bottom);

                    auto [it, inserted] = m_tiles.try_emplace({tx, tz});
                    m_directoryDirty |= inserted;
                    auto& tile       = it->second;
                    tile.lastContact = m_time;

                    for (int y = z0; y < z1; ++y)
                    {
                        for (int x = x0; x < x1; ++x)
                        {
                            const DSMath::Vector2 delta = DSMath::Vector2(x + 0.5f, y + 0.5f) - from;
                            const float t               = lengthSq > 0 ? std::clamp(delta.Dot(segment) / lengthSq, 0.0f, 1.0f) : 0.0f;
                            const float distance        = (delta - segment * t).Length();
                            const float coverage        = std::clamp(edge - distance, 0.0f, 1.0f);
                            if (coverage == 0.0f)
                            {
                                continue;
                            }

                            // タイヤ幅を横切る方向を横軸、走行距離を縦軸とする。列を少し傾けて横溝を斜めにつなぐ。
                            const float side = delta.Dot(across) / radius;
                            const float cycle = startPhase + delta.Dot(along) * (METRES_PER_PIXEL / TREAD_PITCH) - 0.19f * side;
                            const float row = cycle - std::round(cycle);

                            // 中央のブロックは、上下が平らで両端が細い六角形。上下の段で斜辺が同じ向きにつながる。
                            const float rowDistance = std::abs(row);
                            const float flank = std::abs(side - 0.48f * row) + 0.67f * rowDistance;
                            const float centreEdge = (0.48f - flank) * radius;

                            // 両肩は中央ブロックの斜辺に沿って切り欠く。二つの輪郭の隙間に砂が細く残る。
                            const float shoulderEdge = (flank - 0.68f) * radius;
                            const float rowEdge = (0.34f - rowDistance) * (TREAD_PITCH / METRES_PER_PIXEL);
                            const float blockEdge = (std::min)(rowEdge, (std::max)(centreEdge, shoulderEdge));

                            // ゴムの突起が砂を深く押し、溝の下には浅い轍だけが残る。境界は1テクセル幅でぼかす。
                            const float block = std::clamp(0.5f + blockEdge, 0.0f, 1.0f);
                            const float depth = coverage * (0.16f + 0.84f * block);
                            const auto value = static_cast<std::uint8_t>(255 * depth);

                            // 既存の跡は経過時間で薄くなる。帯の縁では、残っている跡より浅い押し跡で上書きしない。
                            auto& pixel           = tile.pixels[(y - oz) * TILE_SIZE + x - ox];
                            const float age       = float(m_time) - std::bit_cast<float>(pixel & 0xffffff00u);
                            const float u         = std::clamp((age - FADE_START) / (LIFETIME - FADE_START), 0.0f, 1.0f);
                            const float remaining = (1.0f - u * u * (3.0f - 2.0f * u)) * (pixel & 255u);
                            if (value && (coverage >= 1.0f || value >= remaining))
                            {
                                pixel = timeBits | value;
                            }
                        }
                    }

                    // 前回の描画以降に変更した範囲とまとめ、区画ごとに一度で転送できるようにする。
                    D3D11_BOX box {UINT(x0 - ox), UINT(z0 - oz), 0, UINT(x1 - ox), UINT(z1 - oz), 1};
                    if (tile.dirty)
                    {
                        box.left   = (std::min)(box.left, tile.dirty->left);
                        box.top    = (std::min)(box.top, tile.dirty->top);
                        box.right  = (std::max)(box.right, tile.dirty->right);
                        box.bottom = (std::max)(box.bottom, tile.dirty->bottom);
                    }
                    tile.dirty = box;
                }
            }
        }

        /// <summary>
        /// 寿命を過ぎた区画を除き、区画の索引と変更されたテクセルを転送する内部関数
        /// </summary>
        /// <returns>描画に使用できる区画データがある場合は true</returns>
        bool DesertRenderer::Upload()
        {
            // 最後の接地から寿命を過ぎた区画は、すべての跡が消えているため索引からも外す。
            if (std::erase_if(m_tiles,
                              [this](const auto& item)
                              {
                                  return m_time - item.second.lastContact >= LIFETIME;
                              }))
            {
                m_directoryDirty = true;
            }

            if (m_tiles.empty())
            {
                m_directory.Reset();
                m_view.Reset();
                m_texture.Reset();
                m_capacity = 0;
                return false;
            }

            const auto device = System::Render::GetDevice();
            if (m_tiles.size() > m_capacity)
            {
                // 区画が増えるたびに作り直さずに済むよう、配列の容量を2の累乗に切り上げる。
                const auto capacity = std::bit_ceil(static_cast<UINT>(m_tiles.size()));
                D3D11_TEXTURE2D_DESC desc {};
                desc.Width = desc.Height = TILE_SIZE;
                desc.ArraySize           = capacity;
                desc.MipLevels = desc.SampleDesc.Count = 1;
                desc.Format                            = DXGI_FORMAT_R32_UINT;
                desc.BindFlags                         = D3D11_BIND_SHADER_RESOURCE;

                Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
                Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> view;
                D3D11_SHADER_RESOURCE_VIEW_DESC srv {};
                srv.Format                   = desc.Format;
                srv.ViewDimension            = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
                srv.Texture2DArray.ArraySize = capacity;
                srv.Texture2DArray.MipLevels = 1;
                if (FAILED(device->CreateTexture2D(&desc, nullptr, texture.GetAddressOf()))
                    || FAILED(device->CreateShaderResourceView(texture.Get(), &srv, view.GetAddressOf())))
                {
                    return false;
                }

                m_texture  = std::move(texture);
                m_view     = std::move(view);
                m_capacity = capacity;

                // 作り直した配列には跡が入っていない。全区画を再割り当てと再転送の対象にする。
                for (auto& [key, tile] : m_tiles)
                {
                    tile.slice = -1;
                }
                m_directoryDirty = true;
            }

            if (m_directoryDirty)
            {
                // 使用中の層を先に確保し、新しい区画だけに空いている層を割り当てる。
                std::vector<bool> occupied(m_capacity);
                for (const auto& [key, tile] : m_tiles)
                {
                    if (tile.slice >= 0)
                    {
                        occupied[tile.slice] = true;
                    }
                }

                std::vector<std::array<int, 4>> entries;
                int next = 0;
                for (auto& [key, tile] : m_tiles)
                {
                    if (tile.slice < 0)
                    {
                        while (occupied[next])
                        {
                            ++next;
                        }
                        tile.slice = next++;
                        tile.dirty = D3D11_BOX {0, 0, 0, TILE_SIZE, TILE_SIZE, 1};
                    }

                    // シェーダーの二分探索に合わせ、区画座標の順に対応する層番号を並べる。
                    entries.push_back({key.first, key.second, tile.slice, 0});
                }

                D3D11_TEXTURE1D_DESC desc {};
                desc.Width     = UINT(entries.size());
                desc.MipLevels = desc.ArraySize = 1;
                desc.Format                     = DXGI_FORMAT_R32G32B32A32_SINT;
                desc.Usage                      = D3D11_USAGE_IMMUTABLE;
                desc.BindFlags                  = D3D11_BIND_SHADER_RESOURCE;
                const D3D11_SUBRESOURCE_DATA data {entries.data(), desc.Width * 16u, 0};
                Microsoft::WRL::ComPtr<ID3D11Texture1D> directory;
                if (FAILED(device->CreateTexture1D(&desc, &data, directory.GetAddressOf()))
                    || FAILED(device->CreateShaderResourceView(directory.Get(), nullptr, m_directory.ReleaseAndGetAddressOf())))
                {
                    return false;
                }
                m_directoryDirty = false;
            }

            for (auto& [key, tile] : m_tiles)
            {
                if (!tile.dirty)
                {
                    continue;
                }

                // 転送の始点は更新矩形の左上。元データの行間隔には区画全体の横幅を指定する。
                const auto& box   = *tile.dirty;
                const auto* first = tile.pixels.data() + box.top * TILE_SIZE + box.left;
                System::Render::GetDeviceContext()->UpdateSubresource(m_texture.Get(), tile.slice, &box, first, TILE_SIZE * sizeof(*first), 0);
                tile.dirty.reset();
            }
            return true;
        }
    }  // namespace Component
}  // namespace Game
