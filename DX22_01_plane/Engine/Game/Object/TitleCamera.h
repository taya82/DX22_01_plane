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

            void SetTarget(my::observer_ptr<TitleCar> target, const DirectX::SimpleMath::Vector3& landingPosition, bool playLanding);

        protected:
            void OnAwake() override;

        private:
            float m_yaw   = 0.0f;
            float m_pitch = 0.0f;

            my::observer_ptr<Component::PerspectiveCamera> m_pCamera;

            my::observer_ptr<TitleCar> m_targetCar;
            float m_landingTime = 0.0f;
            float m_launchTime  = 0.0f;

            // 空転から発進までの揺れ
            float m_launchShakeTime                          = 0.0f;
            DirectX::SimpleMath::Vector3 m_launchShakeOffset = DirectX::SimpleMath::Vector3::Zero;

        private:
            void UpdateLanding(float deltaTime);

            void UpdateLaunch(float deltaTime);

            void UpdateLaunchShake(float deltaTime);

            void UpdateLookDirection();
        };
    }  // namespace Object
}  // namespace Game
