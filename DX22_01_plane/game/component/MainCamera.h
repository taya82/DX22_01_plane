#pragma once

#include "Camera.h"
#include "common/TypeInfoMacro.h"

namespace Game
{
    namespace Component
    {
        class Transform;

        /// <summary>
        /// メインカメラコンポーネント
        /// </summary>
        class MainCamera : public Camera
        {
            TYPE_INFO(MainCamera, &Camera::s_typeInfo);

        private:
            // カリング用の視錐台
            DirectX::BoundingFrustum m_frustum;

            my::observer_ptr<Transform> m_targetTransform;

            float m_targetDirection = 0.0f;
            bool m_isBonnetView     = false;

        private:
            // 定数バッファ用の構造体
            struct CameraBufferData
            {
                DirectX::SimpleMath::Vector3 position;
                BOOL dummy = FALSE;
            };

        public:
            MainCamera();

            void Initialize() override;

            void LateUpdate() override;
            void BeginScene() override;

            [[nodiscard]] bool Intersects(const DirectX::BoundingBox& bounds) const override
            {
                return m_frustum.Intersects(bounds);
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] auto frustum() const -> const DirectX::BoundingFrustum&
            {
                return m_frustum;
            }

            // --- セッター ---

            void SetTarget(my::observer_ptr<Transform> target)
            {
                m_targetTransform = target;
            }

            void SetTargetAngle(float deg)
            {
                m_targetDirection = DirectX::XMConvertToRadians(deg);
            }
        };
    }  // namespace Component
}  // namespace Game