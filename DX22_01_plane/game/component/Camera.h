#pragma once

#include <DirectXCollision.h>
#include <SimpleMath.h>
#include <my/observer_ptr.h>

#include "Component.h"

namespace Game
{
    namespace Component
    {
        class Transform;

        /// <summary>
        /// カメラの基底クラス
        /// </summary>
        class Camera : public Component
        {
        protected:
            DirectX::SimpleMath::Vector3 m_lookAt;

            // 行列
            DirectX::SimpleMath::Matrix m_viewMatrix;
            DirectX::SimpleMath::Matrix m_projectionMatrix;

            // トランスフォーム
            my::observer_ptr<Game::Component::Transform> m_pTransform;

        public:
            // クラスごとの型情報
            static inline const my::type_info s_typeInfo {&Component::s_typeInfo};

        public:
            Camera();

            void Initialize() override;
            
            virtual void BeginScene() = 0;

            [[nodiscard]] virtual bool Intersects(const DirectX::BoundingBox& bounds) const = 0;

        public:
            // --- ゲッター ---

            [[nodiscard]] auto typeInfo() const -> const my::type_info& override
            {
                return Camera::s_typeInfo;
            }

            // --- セッター ---

            void SetLookAt(const DirectX::SimpleMath::Vector3& position)
            {
                m_lookAt = position;
            }
        };
    }  // namespace Component
}  // namespace Game