#pragma once

#include <SimpleMath.h>
#include <cstdint>
#include <map>
#include <utility>
#include <vector>

#include "Component.h"
#include "Engine/Common/TypeInfoMacro.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 地面の区画ごとにタイヤ跡の深さと記録時刻を保持し、寿命を迎えた区画を取り除く。
        /// </summary>
        class TireTrackSystem : public Component
        {
            TYPE_INFO(TireTrackSystem, &Component::s_typeInfo);

        public:
            static constexpr int TILE_SIZE          = 256;
            static constexpr float FADE_START       = 4.0f;
            static constexpr float LIFETIME         = 20.0f;
            static constexpr float METRES_PER_PIXEL = 0.0625f;
            static constexpr float TREAD_PITCH      = 0.27f;  // トレッドが進行方向に一段分の模様を繰り返す間隔（メートル）

            static constexpr DirectX::SimpleMath::Rectangle TILE_BOUNDS {0, 0, TILE_SIZE, TILE_SIZE};

            /// <summary>
            /// 1区画分の押し跡。新しい区画は未接触の部分も含めて全体を変更範囲とする。
            /// </summary>
            struct Tile
            {
                std::vector<std::uint32_t> pixels    = std::vector<std::uint32_t>(TILE_SIZE * TILE_SIZE);
                DirectX::SimpleMath::Rectangle dirty = TILE_BOUNDS;
                double lastContact                   = 0.0;
            };

            // 区画はＸ座標、次にＺ座標の順で保持する。
            using TileKey = std::pair<int, int>;
            using TileMap = std::map<TileKey, Tile>;

        public:
            using Component::Component;

            void FixedUpdate() override;
            void LateUpdate() override;

            void Stamp(DirectX::SimpleMath::Vector2 from, DirectX::SimpleMath::Vector2 to, float width, float travelSign, float& phase);
            void ClearChanges();

        public:
            // --- ゲッター ---

            /// <summary>
            /// タイヤ跡の経過時間の計算に使う現在時刻を取得する。
            /// </summary>
            /// <returns>各区画の記録時刻と同じ基準のシミュレーション時刻 [s]</returns>
            [[nodiscard]] double GetTime() const
            {
                return m_time;
            }

            /// <summary>
            /// タイヤ跡を記録している区画を取得する。
            /// </summary>
            /// <returns>区画のＸ座標、次にＺ座標の順に並んだ記録への参照</returns>
            [[nodiscard]] const TileMap& GetTiles() const
            {
                return m_tiles;
            }

            /// <summary>
            /// 区画の索引を更新する必要があるかどうかを判定する。
            /// </summary>
            /// <returns>前回の変更反映後に区画の追加または削除があった場合はtrue</returns>
            [[nodiscard]] bool HasLayoutChanged() const
            {
                return m_layoutChanged;
            }

        private:
            TileMap m_tiles;
            double m_time        = 0.0;
            bool m_layoutChanged = false;
        };
    }  // namespace Component
}  // namespace Game
