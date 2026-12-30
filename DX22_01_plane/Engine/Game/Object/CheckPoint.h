#pragma once

#include <SimpleMath.h>
#include <array>
#include <memory>
#include <optional>

#include "Engine/Game/Data/RecoveryPoint.h"
#include "Engine/Graphics/Assets/Sprite.h"
#include "GameObject.h"

namespace Graphics
{
    namespace Assets
    {
        class Shader;
    }  // namespace Assets
}  // namespace Graphics

namespace Game
{
    namespace Component
    {
        class SpriteRenderer;
    }  // namespace Component

    namespace Object
    {
        /// <summary>
        /// 半円ゲートの表示と、車の移動線分が開口部を通過したかの判定を行う
        /// </summary>
        class CheckPoint : public GameObject
        {
            TYPE_INFO(CheckPoint, &GameObject::s_typeInfo);

        public:
            /// <summary>
            /// チェックポイントの情報をまとめた構造体
            /// </summary>
            struct Placement
            {
                DirectX::SimpleMath::Vector3 base;                                // 開口部の下辺中央（ワールド座標）
                float yaw;                                                        // 正方向が+Zのときを0度とする
                float radius;                                                     // 開口部の内半径 [m]
                std::optional<Data::RecoveryPoint> recoveryPoint = std::nullopt;  // 省略時はゲート手前の地面から求める
            };

        public:
            CheckPoint(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene, const Placement& placement);

            void Update() override;

            [[nodiscard]] std::optional<float> FindCrossing(const DirectX::SimpleMath::Vector3& from, const DirectX::SimpleMath::Vector3& to) const;

        public:
            // --- ゲッター ---

            [[nodiscard]] float GetPassEffectProgress() const;

            // --- セッター ---

            void SetShaders(const std::shared_ptr<const Graphics::Assets::Shader>& vertexShader,
                            const std::shared_ptr<const Graphics::Assets::Shader>& gateShader,
                            const std::shared_ptr<const Graphics::Assets::Shader>& waveShader);
            void SetHighlighted(bool highlighted);
            void MarkPassed(const DirectX::SimpleMath::Vector3& carVelocity);
            void SetVisible(bool visible);

        protected:
            void OnAwake() override;

        protected:
            // --- ゲッター ---

            virtual DirectX::SimpleMath::Color GetHighlightColor() const
            {
                return {1.0f, 1.0f, 1.0f, 1.0f};
            }

        private:
            struct WaveArch
            {
                my::observer_ptr<Component::SpriteRenderer> renderer;
                std::shared_ptr<Graphics::Assets::Material> material;
            };

            static constexpr std::size_t WAVE_COUNT = 4;
            static constexpr float WAVE_INTERVAL    = 0.09f;  // 隣り合うアーチの発生間隔 [s]
            static constexpr float WAVE_LIFETIME    = 0.21f;  // 1本が現れてから消えるまで [s]
            static constexpr float WAVE_DURATION    = (WAVE_COUNT - 1) * WAVE_INTERVAL + WAVE_LIFETIME;

            Placement m_placement;
            Graphics::Assets::Sprite m_sprite;
            my::observer_ptr<Component::SpriteRenderer> m_renderer;
            std::array<WaveArch, WAVE_COUNT> m_waveArches {};
            DirectX::SimpleMath::Vector3 m_passVelocity;   // 通過時の車速（ゲートのローカル座標）[m/s]
            DirectX::SimpleMath::Vector3 m_waveDirection;
            float m_passElapsed = WAVE_DURATION;

        private:
            void UpdatePassWave();
        };
    }  // namespace Object
}  // namespace Game
