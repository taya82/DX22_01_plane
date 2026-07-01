#pragma once

#include "Camera.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// デフォルトカメラコンポーネント
        /// </summary>
        class DefaultCamera : public Camera
        {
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
            // クラスごとの型情報
            static inline const my::type_info s_typeInfo {&Camera::s_typeInfo};

        public:
            void Initialize() override;

            void BeginScene() override;

            [[nodiscard]] bool Intersects(const DirectX::BoundingBox& bounds) const override
            {
                return m_frustum.Intersects(bounds);
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] auto typeInfo() const -> const my::type_info& override
            {
                return DefaultCamera::s_typeInfo;
            }

            [[nodiscard]] auto frustum() const -> const DirectX::BoundingFrustum&
            {
                return m_frustum;
            }
        };
    }  // namespace Component
}  // namespace Game