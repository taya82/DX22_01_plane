#pragma once

#include <SimpleMath.h>
#include <optional>

#include "Engine/Graphics/Assets/Sprite.h"
#include "GameObject.h"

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
                DirectX::SimpleMath::Vector3 base;  // 開口部の下辺中央（ワールド座標）
                float yaw;                          // 正方向が+Zのときを0度とする
                float radius;                       // 開口部の内半径 [m]
            };

        public:
            CheckPoint(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene, const Placement& placement);

            [[nodiscard]] static bool LoadAssets();
            [[nodiscard]] std::optional<float> FindCrossing(const DirectX::SimpleMath::Vector3& from, const DirectX::SimpleMath::Vector3& to) const;

        public:
            // --- セッター ---

            void SetHighlighted(bool highlighted);
            void MarkPassed();
            void SetVisible(bool visible);

        protected:
            void OnAwake() override;

        protected:
            // --- ゲッター ---

            virtual const char* GetShaderEntry() const
            {
                return "main";
            }

            virtual DirectX::SimpleMath::Color GetHighlightColor() const
            {
                return {0.12f, 0.94f, 1.0f, 1.0f};
            }

        private:
            Placement m_placement;
            Graphics::Assets::Sprite m_sprite;
            my::observer_ptr<Component::SpriteRenderer> m_renderer;
        };
    }  // namespace Object
}  // namespace Game
