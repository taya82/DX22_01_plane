#pragma once

#include <d3d11.h>

#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <vector>
#include <wrl/client.h>

#include "MeshRenderer.h"
#include "engine/game/object/Car.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 砂地に残るタイヤ跡を区画ごとに記録し、地形の描画時にシェーダーへ渡す。
        /// </summary>
        class DesertRenderer final : public MeshRenderer
        {
            TYPE_INFO(DesertRenderer, &MeshRenderer::s_typeInfo);

        public:
            explicit DesertRenderer(Game::Object::GameObject& owner);

            void FixedUpdate() override;
            void Draw() override;

            void RecordContacts(const Game::Object::Car& car, bool beginRun);

        private:
            static constexpr int TILE_SIZE          = 256;
            static constexpr float FADE_START       = 4.0f;
            static constexpr float LIFETIME         = 20.0f;
            static constexpr float METRES_PER_PIXEL = 0.0625f;
            static constexpr float TREAD_PITCH      = 0.27f;  // トレッドが進行方向に一段分の模様を繰り返す間隔（メートル）

        private:
            /// <summary>
            /// 1区画分の押し跡と、次回の描画に必要な転送範囲を保持する。
            /// </summary>
            struct Tile
            {
                std::vector<std::uint32_t> pixels = std::vector<std::uint32_t>(TILE_SIZE * TILE_SIZE);
                std::optional<D3D11_BOX> dirty;
                double lastContact = 0.0;
                int slice          = -1;
            };

        private:
            // 各輪の直前の接地点と、その地点でのトレッド模様の位相。
            std::array<std::optional<DirectX::SimpleMath::Vector2>, Game::Object::Car::WHEEL_COUNT> m_previous;
            std::array<float, Game::Object::Car::WHEEL_COUNT> m_treadPhase;

            // 区画はシェーダーの二分探索と同じ順序（Ｘ座標、次にＺ座標）で保持する。
            std::map<std::pair<int, int>, Tile> m_tiles;
            double m_time;

            // タイヤ跡のテクスチャ配列と、区画座標から配列の層を引く索引。
            UINT m_capacity;
            bool m_directoryDirty;
            Microsoft::WRL::ComPtr<ID3D11Texture2D> m_texture;
            Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_view;
            Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_directory;

        private:
            void Stamp(DirectX::SimpleMath::Vector2 from, DirectX::SimpleMath::Vector2 to, float width, float travelSign, float& phase);
            [[nodiscard]] bool Upload();
        };
    }  // namespace Component
}  // namespace Game
