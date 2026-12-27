#pragma once

#include <SimpleMath.h>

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
        /// 走行範囲の外周で車を止め、車が近づいた部分だけを表示する壁
        /// </summary>
        class StageWall : public GameObject
        {
            TYPE_INFO(StageWall, &GameObject::s_typeInfo);

        public:
            /// <summary>
            /// 壁の内側の面を基準とした配置情報
            /// </summary>
            struct Placement
            {
                DirectX::SimpleMath::Vector3 center;  // 描画面の中心（ワールド座標）
                float yaw;                            // マップの外側が+Zのときを0度とする
                float width;                          // 幅 [m]
                float height;                         // 高さ [m]
            };

        public:
            StageWall(Core::Layer layer,
                      my::observer_ptr<Scene::GameScene> scene,
                      const Placement& placement,
                      my::observer_ptr<Component::Transform> target);

            void LateUpdate() override;

        protected:
            void OnAwake() override;

        private:
            Placement m_placement;
            my::observer_ptr<Component::Transform> m_target;
            Graphics::Assets::Sprite m_sprite;
            my::observer_ptr<Component::SpriteRenderer> m_renderer;
        };
    }  // namespace Object
}  // namespace Game
