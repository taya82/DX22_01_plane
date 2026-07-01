#pragma once

#include "Camera.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メインカメラコンポーネント
        /// </summary>
        class MainCamera : public Camera
        {
        private:
            // カリング用の視錐台
            DirectX::BoundingFrustum m_frustum;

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
            // クラスごとの型情報
            static inline const my::type_info s_typeInfo {&Camera::s_typeInfo};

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

            [[nodiscard]] auto typeInfo() const -> const my::type_info& override
            {
                return MainCamera::s_typeInfo;
            }

            [[nodiscard]] auto frustum() const -> const DirectX::BoundingFrustum&
            {
                return m_frustum;
            }

            // --- セッター ---

            void SetTargetAngle(float deg)
            {
                m_targetDirection = DirectX::XMConvertToRadians(deg);
            }
        };
    }  // namespace Component
}  // namespace Game