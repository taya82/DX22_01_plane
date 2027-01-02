//インクルード=================================================
#include "DesertRenderer.h"

#include <algorithm>
#include <array>
#include <bit>
#include <utility>
#include <vector>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Game/Debug/GameProfiler.h"
#include "Engine/Graphics/Resources/BufferWriter.h"
#include "Engine/System/Render/Device.h"

namespace Game
{
    namespace Component
    {
        namespace
        {
            constexpr int TILE_SIZE = TireTrackSystem::TILE_SIZE;
        }  // namespace

        /// <summary>
        /// 地形に描画するタイヤ跡の参照元を設定する。
        /// </summary>
        /// <param name="owner">地形を所有するゲームオブジェクト</param>
        /// <param name="trackSystem">地面に記録されたタイヤ跡の参照元</param>
        DesertRenderer::DesertRenderer(Game::Object::GameObject& owner, my::observer_ptr<TireTrackSystem> trackSystem) :
            MeshRenderer(owner),
            m_pTrackSystem(trackSystem)
        {
#if defined(ENABLE_PROFILER)
            SetGPUProfilePass(Game::Debug::GameProfiler::GetItems().desert);
#endif
        }

        /// <summary>
        /// タイヤ跡の描画資源を設定して地形を描画する。
        /// </summary>
        /// <param name="camera">区画の表示判定に使用するカメラ</param>
        void DesertRenderer::Draw(const System::Scene::RenderCamera& camera)
        {
            const auto tileCount = m_pTrackSystem ? m_pTrackSystem->GetTiles().size() : 0;
            const float time     = m_pTrackSystem ? float(m_pTrackSystem->GetTime()) : 0.0f;
            const bool ready     = m_pTrackSystem && Upload();
            GAME_PROFILE_COUNT(tiles, tileCount);
            GAME_PROFILE_COUNT(capacity, m_capacity);
            GAME_PROFILE_COUNT(textureBytes, m_capacity * TILE_SIZE * TILE_SIZE * 4u);

            // 区画数がゼロなら、地形シェーダーはタイヤ跡の検索を省略する。
            const Common::Math::Vector4 layout(1.0f / TireTrackSystem::METRES_PER_PIXEL, TILE_SIZE, ready ? float(tileCount) : 0.0f, 0);
            const Common::Math::Vector4 timing(time, TireTrackSystem::FADE_START, TireTrackSystem::LIFETIME, TireTrackSystem::TREAD_PITCH);
            const std::array<Common::Math::Vector4, 3> mapping {layout, timing, m_trackBounds};
            Graphics::Resources::BufferWriter::WriteBuffer("TireTrackBuffer", mapping);

            // 地形シェーダーのスロット2に跡の配列、スロット3に区画の索引を渡す。
            ID3D11ShaderResourceView* views[] {m_view.Get(), m_directory.Get()};
            const auto context = System::Render::GetDeviceContext();
            context->PSSetShaderResources(2, 2, views);

            MeshRenderer::Draw(camera);

            // 後続の描画に地形専用の設定を持ち越さないよう、使用したスロットを空ける。
            ID3D11ShaderResourceView* empty[2] {};
            context->PSSetShaderResources(2, 2, empty);
        }

        /// <summary>
        /// 区画の索引と変更されたテクセルを転送する。
        /// </summary>
        /// <returns>描画に使用できる区画データがある場合はtrue</returns>
        bool DesertRenderer::Upload()
        {
            GAME_PROFILE_CPU(trackUpload);
            const auto& tiles = m_pTrackSystem->GetTiles();
            if (tiles.empty())
            {
                m_directory.Reset();
                m_view.Reset();
                m_texture.Reset();
                m_slices.clear();
                m_capacity = 0;
                m_pTrackSystem->ClearChanges();
                return false;
            }

            if (!EnsureCapacity(static_cast<UINT>(tiles.size())))
            {
                return false;
            }

            // 配列の作り直し後は、変更のない区画も含めて全体を転送する。
            const bool uploadAll = !m_directory;
            if ((uploadAll || m_pTrackSystem->HasLayoutChanged()) && !UpdateDirectory())
            {
                return false;
            }

            for (const auto& [key, tile] : tiles)
            {
                const auto& area = uploadAll ? TireTrackSystem::TILE_BOUNDS : tile.dirty;
                if (area.IsEmpty())
                {
                    continue;
                }

                // 転送の始点は更新矩形の左上。元データの行間隔には区画全体の横幅を指定する。
                const D3D11_BOX box {UINT(area.x), UINT(area.y), 0, UINT(area.x + area.width), UINT(area.y + area.height), 1};
                const auto* first = tile.pixels.data() + box.top * TILE_SIZE + box.left;
                System::Render::GetDeviceContext()->UpdateSubresource(m_texture.Get(), m_slices.at(key), &box, first, TILE_SIZE * sizeof(*first), 0);
                GAME_PROFILE_COUNT(uploadBytes, (box.right - box.left) * (box.bottom - box.top) * 4u);
            }

            // 描画資源の準備に失敗した場合は、変更範囲を次回の描画まで残す。
            m_pTrackSystem->ClearChanges();
            return true;
        }

        /// <summary>
        /// 全区画を格納できるようにテクスチャ配列を必要に応じて拡張する。
        /// </summary>
        /// <param name="tileCount">テクスチャ配列に格納する区画数</param>
        /// <returns>既存の容量で足りる場合、または配列を拡張できた場合はtrue</returns>
        bool DesertRenderer::EnsureCapacity(UINT tileCount)
        {
            if (tileCount <= m_capacity)
            {
                return true;
            }

            const auto device = System::Render::GetDevice();

            // 区画が増えるたびに作り直さずに済むよう、配列の容量を2の累乗に切り上げる。
            const auto capacity = std::bit_ceil(tileCount);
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
            GAME_PROFILE_COUNT(reallocations, 1);

            // 新しい配列では区画ごとの層を割り当て直す。
            m_slices.clear();
            m_directory.Reset();
            return true;
        }

        /// <summary>
        /// 既存の区画の層を維持し、新しい区画に空きの層を割り当てて索引を作り直す。
        /// </summary>
        /// <returns>区画座標と配列の層を対応付ける索引テクスチャとビューを作成できた場合はtrue</returns>
        bool DesertRenderer::UpdateDirectory()
        {
            const auto& tiles = m_pTrackSystem->GetTiles();
            std::erase_if(m_slices,
                          [&tiles](const auto& item)
                          {
                              return !tiles.contains(item.first);
                          });

            std::vector<bool> occupied(m_capacity);
            for (const auto& [key, slice] : m_slices)
            {
                occupied[slice] = true;
            }

            std::vector<std::array<int, 4>> entries;
            entries.reserve(tiles.size());
            auto minZ = tiles.begin()->first.second;
            auto maxZ = minZ;
            int next  = 0;
            for (const auto& [key, tile] : tiles)
            {
                auto [it, inserted] = m_slices.try_emplace(key);
                if (inserted)
                {
                    while (occupied[next])
                    {
                        ++next;
                    }
                    it->second = next++;
                }

                // シェーダーの二分探索に合わせ、区画座標の順に対応する層番号を並べる。
                entries.push_back({key.first, key.second, it->second, 0});
                minZ = (std::min)(minZ, key.second);
                maxZ = (std::max)(maxZ, key.second);
            }

            const auto device = System::Render::GetDevice();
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
            GAME_PROFILE_COUNT(uploadBytes, data.SysMemPitch);

            // Xは索引の先頭と末尾から取得できる。右端と下端は範囲に含めない。
            m_trackBounds =
                Common::Math::Vector4(float(entries.front()[0]), float(minZ), float(entries.back()[0] + 1), float(maxZ + 1)) * float(TILE_SIZE);
            return true;
        }
    }  // namespace Component
}  // namespace Game
