#pragma once

#include "Camera.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// デフォルトカメラコンポーネント
        /// </summary>
        class PerspectiveCamera : public Camera
        {
            TYPE_INFO(PerspectiveCamera, &Camera::s_typeInfo);

        private:
            // カリング用の視錐台
            DirectX::BoundingFrustum m_frustum;

        private:
            // 定数バッファ用の構造体
            struct CameraBufferData
            {
                DirectX::SimpleMath::Vector3 position;
                BOOL dummy = FALSE;
            };

        public:
            void Initialize() override;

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
        };
    }  // namespace Component
}  // namespace Game