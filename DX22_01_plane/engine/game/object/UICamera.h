#pragma once

#include "GameObject.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// UIカメラ
        /// </summary>
        class UICamera : public GameObject
        {
            TYPE_INFO(UICamera, &GameObject::s_typeInfo);

        public:
            explicit UICamera(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);

        protected:
            void OnAwake() override;

        };
    }  // namespace Object
}  // namespace Game