#pragma once

#include "Camera.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// UIカメラコンポーネント
        /// </summary>
        class UICamera : public Camera
        {
        private:
            DirectX::BoundingOrientedBox m_orthoBox;

        public:
            // クラスごとの型情報
            static inline const my::type_info s_typeInfo {&Camera::s_typeInfo};

        public:
            void Initialize() override;

            void BeginScene() override;

            [[nodiscard]] bool Intersects(const DirectX::BoundingBox& bounds) const override
            {
                return m_orthoBox.Intersects(bounds);
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] auto typeInfo() const -> const my::type_info& override
            {
                return UICamera::s_typeInfo;
            }
        };
    }  // namespace Component
}  // namespace Game