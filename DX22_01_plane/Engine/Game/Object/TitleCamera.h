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
        class Transform;
    }  // namespace Component

    namespace Object
    {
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
            /// ターゲットを設定する。次回の更新で一度だけ、着地点の右前方にカメラを配置する。
            /// </summary>
            /// <param name="target">着地点の水平位置と車の向きの基準となるTransform</param>
            void SetTarget(my::observer_ptr<Component::Transform> target)
            {
                m_targetTransform        = target;
                m_initialPositionApplied = false;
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

            my::observer_ptr<Component::Transform> m_targetTransform;
            bool m_initialPositionApplied = false;

            bool m_wasWindowActive = false;

        private:
            void RotateByMouseInput();

            void UpdateLookDirection();

            void MoveByKeyInput(float deltaTime);
        };
    }  // namespace Object
}  // namespace Game