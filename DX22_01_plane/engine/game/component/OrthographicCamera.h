#pragma once

#include "Camera.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 平行投影カメラコンポーネント
        /// </summary>
        class OrthographicCamera : public Camera
        {
            TYPE_INFO(OrthographicCamera, &Camera::s_typeInfo);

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