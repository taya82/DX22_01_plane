#pragma once

#include "Camera.h"
#include "common/TypeInfoMacro.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// UIカメラコンポーネント
        /// </summary>
        class UICamera : public Camera
        {
            TYPE_INFO(UICamera, &Camera::s_typeInfo);

        private:
            DirectX::BoundingOrientedBox m_orthoBox;

        public:
            void Initialize() override;

            void BeginScene() override;

            [[nodiscard]] bool Intersects(const DirectX::BoundingBox& bounds) const override
            {
                return m_orthoBox.Intersects(bounds);
            }
        };
    }  // namespace Component
}  // namespace Game