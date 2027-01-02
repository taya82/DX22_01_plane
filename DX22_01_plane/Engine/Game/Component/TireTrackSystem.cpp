//インクルード=================================================
#include "TireTrackSystem.h"

#include <algorithm>
#include <bit>
#include <cmath>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Utility/Timer.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 物理更新に合わせて、タイヤ跡の経過時間を進める。
        /// </summary>
        void TireTrackSystem::FixedUpdate()
        {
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
                        pixel             = stamp > 0 ? (std::bit_cast<std::uint32_t>(stamp) & 0xffffff00u) | (pixel & 255u) : 0u;
                    }

                    // 区画内の時刻をすべて書き換えたので、区画全体を変更範囲とする。
                    tile.dirty = TILE_BOUNDS;
                }
            }
        }

        /// <summary>
        /// 最後の接地から寿命を過ぎた区画を、全車輪の固定更新が終わってから取り除く。
        /// </summary>
        void TireTrackSystem::LateUpdate()
        {
            if (std::erase_if(m_tiles,
                              [this](const auto& item)
                              {
                                  return m_time - item.second.lastContact >= LIFETIME;
                              }))
            {
                m_layoutChanged = true;
            }
        }

        /// <summary>
        /// 2つの接地点の間にタイヤ幅の帯を描き、通過した区画の押し跡を更新する。
        /// </summary>
        /// <param name="from">直前の接地点のワールドＸＺ座標</param>
        /// <param name="to">現在の接地点のワールドＸＺ座標</param>
        /// <param name="width">タイヤの全幅（メートル）</param>
        /// <param name="travelSign">前進は正、後退は負</param>
        /// <param name="phase">前回の模様の位相。今回の終点に合わせて更新する</param>
        void TireTrackSystem::Stamp(Common::Math::Vector2 from, Common::Math::Vector2 to, float width, float travelSign, float& phase)
        {
            // 前進と後退で位相の進む向きを変え、接地点をまたいで模様をつなぐ。
            const Common::Math::Vector2 motion = to - from;
            const float length                 = motion.Length();
            if (length < 0.00001f)
            {
                return;
            }

            const Common::Math::Vector2 along = motion * (travelSign / length);
            const Common::Math::Vector2 across(-along.y, along.x);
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
            const Common::Math::Vector2 segment = to - from;
            const float lengthSq                = segment.LengthSquared();

            for (int tz = tileOf(top); tz <= tileOf(bottom - 1); ++tz)
            {
                for (int tx = tileOf(left); tx <= tileOf(right - 1); ++tx)
                {
                    // 帯の外接矩形をこの区画の境界で切り、重なる部分だけを走査する。
                    const int ox = tx * TILE_SIZE, oz = tz * TILE_SIZE;
                    const int x0 = (std::max)(ox, left), x1 = (std::min)(ox + TILE_SIZE, right);
                    const int z0 = (std::max)(oz, top), z1 = (std::min)(oz + TILE_SIZE, bottom);

                    auto [it, inserted] = m_tiles.try_emplace({tx, tz});
                    m_layoutChanged |= inserted;
                    auto& tile       = it->second;
                    tile.lastContact = m_time;

                    for (int y = z0; y < z1; ++y)
                    {
                        for (int x = x0; x < x1; ++x)
                        {
                            const Common::Math::Vector2 delta = Common::Math::Vector2(x + 0.5f, y + 0.5f) - from;
                            const float t                     = lengthSq > 0 ? std::clamp(delta.Dot(segment) / lengthSq, 0.0f, 1.0f) : 0.0f;
                            const float distance              = (delta - segment * t).Length();
                            const float coverage              = std::clamp(edge - distance, 0.0f, 1.0f);
                            if (coverage == 0.0f)
                            {
                                continue;
                            }

                            // タイヤ幅を横切る方向を横軸、走行距離を縦軸とする。列を少し傾けて横溝を斜めにつなぐ。
                            const float side  = delta.Dot(across) / radius;
                            const float cycle = startPhase + delta.Dot(along) * (METRES_PER_PIXEL / TREAD_PITCH) - 0.19f * side;
                            const float row   = cycle - std::round(cycle);

                            // 中央のブロックは、上下が平らで両端が細い六角形。上下の段で斜辺が同じ向きにつながる。
                            const float rowDistance = std::abs(row);
                            const float flank       = std::abs(side - 0.48f * row) + 0.67f * rowDistance;
                            const float centreEdge  = (0.48f - flank) * radius;

                            // 両肩は中央ブロックの斜辺に沿って切り欠く。二つの輪郭の隙間に砂が細く残る。
                            const float shoulderEdge = (flank - 0.68f) * radius;
                            const float rowEdge      = (0.34f - rowDistance) * (TREAD_PITCH / METRES_PER_PIXEL);
                            const float blockEdge    = (std::min)(rowEdge, (std::max)(centreEdge, shoulderEdge));

                            // ゴムの突起が砂を深く押し、溝の下には浅い轍だけが残る。境界は1テクセル幅でぼかす。
                            const float block = std::clamp(0.5f + blockEdge, 0.0f, 1.0f);
                            const float depth = coverage * (0.16f + 0.84f * block);
                            const auto value  = static_cast<std::uint8_t>(255 * depth);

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

                    // 同じ区画に複数の車輪や固定更新で書き込んだ範囲をまとめる。
                    const Common::Math::Rectangle area(x0 - ox, z0 - oz, x1 - x0, z1 - z0);
                    tile.dirty = tile.dirty.IsEmpty() ? area : Common::Math::Rectangle::Union(tile.dirty, area);
                }
            }
        }

        /// <summary>
        /// 変更の反映が完了したら、押し跡を残して区画の増減と変更範囲をリセットする。
        /// </summary>
        void TireTrackSystem::ClearChanges()
        {
            m_layoutChanged = false;
            for (auto& [key, tile] : m_tiles)
            {
                tile.dirty = Common::Math::Rectangle {};
            }
        }
    }  // namespace Component
}  // namespace Game
