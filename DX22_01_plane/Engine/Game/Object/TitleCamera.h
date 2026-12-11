#pragma once

#include <SimpleMath.h>
#include <my/observer_ptr.h>

#include "Engine/Common/TypeInfoMacro.h"
#include "GameObject.h"

namespace Game
{
    namespace Component
    {
        class PerspectiveCamera;
    }  // namespace Component

    namespace Object
    {
        class TitleCar;

        /// <summary>
        /// タイトルカメラ
        /// </summary>
        class TitleCamera : public GameObject
        {
            TYPE_INFO(TitleCamera, &GameObject::s_typeInfo);

        public:
            TitleCamera(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);

            void Update() override;

            /// <summary>
            /// タイトル演出の対象車を設定し、次回の更新で着地点の右前方にカメラを配置する。
            /// </summary>
            /// <param name="target">着地と発進を映す車</param>
            void SetTarget(my::observer_ptr<TitleCar> target)
            {
                m_targetCar              = target;
                m_initialPositionApplied = false;
                m_landingTime            = 0.0f;
                m_launchTime             = 0.0f;
            }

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

            my::observer_ptr<TitleCar> m_targetCar;
            bool m_initialPositionApplied = false;
            float m_landingTime           = 0.0f;
            float m_launchTime            = 0.0f;

            bool m_wasWindowActive = false;

        private:
            void UpdateLanding(float deltaTime);

            void UpdateLaunch(float deltaTime);

            void RotateByMouseInput();

            void UpdateLookDirection();

            void MoveByKeyInput(float deltaTime);
        };
    }  // namespace Object
}  // namespace Game
