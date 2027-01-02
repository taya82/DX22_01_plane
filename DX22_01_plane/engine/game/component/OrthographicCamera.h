#pragma once

#include <DirectXCollision.h>

#include "Camera.h"
#include "Engine/Common/Math/Bounds.h"
#include "Engine/Common/TypeInfoMacro.h"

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
            explicit OrthographicCamera(Game::Object::GameObject& owner) :
                Camera(owner)
            {}

            void Adapt() override;

            [[nodiscard]] bool Intersects(const Common::Math::Bounds& bounds) const override
            {
                return m_orthoBox.Intersects(bounds.ToBoundingBox());
            }

        protected:
            void OnAwake() override;

        private:
            DirectX::BoundingOrientedBox m_orthoBox;
        };
    }  // namespace Component
}  // namespace Game