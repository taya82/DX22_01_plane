#pragma once

#include "GameObject.h"
#include "engine/common/TypeInfoMacro.h"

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
        /// メインカメラ
        /// </summary>
        class MainCamera : public GameObject
        {
            TYPE_INFO(MainCamera, &GameObject::s_typeInfo);

        public:
            explicit MainCamera(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);

            void LateUpdate() override;

            void SetTarget(my::observer_ptr<Component::Transform> target)
            {
                m_targetTransform = target;
            }

        protected:
            void OnAwake() override;

        private:
            my::observer_ptr<Component::PerspectiveCamera> m_camera;
            my::observer_ptr<Component::Transform> m_targetTransform;

            bool m_isBonnetView;
        };
    }  // namespace Object
}  // namespace Game