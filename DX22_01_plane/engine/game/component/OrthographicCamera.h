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

        public:
            explicit OrthographicCamera(my::observer_ptr<Scene::GameScene> scene) : Camera(scene) {}

            void Initialize() override;

            void Adapt() override;

            [[nodiscard]] bool Intersects(const DirectX::BoundingBox& bounds) const override
            {
                return m_orthoBox.Intersects(bounds);
            }

        private:
            DirectX::BoundingOrientedBox m_orthoBox;
        };
    }  // namespace Component
}  // namespace Game