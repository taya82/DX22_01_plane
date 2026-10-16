#pragma once

#include <SimpleMath.h>
#include <my/observer_ptr.h>

#include "GameObject.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Component
    {
        class PerspectiveCamera;
    }

    namespace Object
    {
        /// <summary>
        /// デフォルトカメラ
        /// </summary>
        class DefaultCamera : public GameObject
        {
            TYPE_INFO(DefaultCamera, &GameObject::s_typeInfo);

        public:
            explicit DefaultCamera(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);


            void Update() override;

        protected:
            void OnAwake() override;

        private:
            static constexpr float MOVE_SPEED        = 10.0f;
            static constexpr float MOUSE_SENSITIVITY = 0.0025f;

            float m_yaw   = 0.0f;
            float m_pitch = 0.0f;

            DirectX::SimpleMath::Vector3 m_forward = DirectX::SimpleMath::Vector3::UnitZ;
            DirectX::SimpleMath::Vector3 m_right   = DirectX::SimpleMath::Vector3::UnitX;

            my::observer_ptr<Component::PerspectiveCamera> m_pCamera;

            bool m_wasWindowActive = false;

        private:
            void RotateByMouseInput();

            void UpdateLookDirection();

            void MoveByKeyInput(float deltaTime);
        };
    }  // namespace Object
}  // namespace Game