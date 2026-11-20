#pragma once

#include <SimpleMath.h>
#include <my/observer_ptr.h>

#include "GameObject.h"
#include "engine/common/TypeInfoMacro.h"

namespace Graphics
{
    namespace Data
    {
        struct StandardVertex;
    }
}  // namespace Graphics

namespace Game
{
    namespace Component
    {
        class MeshRenderer;
    }

    namespace Object
    {
        /// <summary>
        /// 地形を描画するゲームオブジェクト
        /// </summary>
        class Ground : public GameObject
        {
            TYPE_INFO(Ground, &GameObject::s_typeInfo);

        public:
            Ground(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);

        protected:
            void OnAwake() override;

        private:
            my::observer_ptr<Component::MeshRenderer> m_pMeshRenderer;
        };
    }  // namespace Object
}  // namespace Game
