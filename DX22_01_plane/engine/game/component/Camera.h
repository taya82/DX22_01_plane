#pragma once

#include <DirectXCollision.h>
#include <SimpleMath.h>
#include <my/observer_ptr.h>

#include "Component.h"
#include "engine/common/TypeInfoMacro.h"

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
            TYPE_INFO(Camera, &Component::s_typeInfo);

        public:
            Camera();

            void Initialize() override;

            virtual void Adapt() = 0;

            [[nodiscard]] virtual bool Intersects(const DirectX::BoundingBox& bounds) const = 0;

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetLookAt() const -> const DirectX::SimpleMath::Vector3&
            {
                return m_lookAt;
            }

            // --- セッター ---

            void SetLookAt(const DirectX::SimpleMath::Vector3& position)
            {
                m_lookAt = position;
            }

        protected:
            DirectX::SimpleMath::Vector3 m_lookAt;

            // 行列
            DirectX::SimpleMath::Matrix m_viewMatrix;
            DirectX::SimpleMath::Matrix m_projectionMatrix;

            // トランスフォーム
            my::observer_ptr<Game::Component::Transform> m_pTransform;
        };
    }  // namespace Component
}  // namespace Game