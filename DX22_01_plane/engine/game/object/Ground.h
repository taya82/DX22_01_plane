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
        class Ground : public GameObject
        {
            TYPE_INFO(Ground, &GameObject::s_typeInfo);

        public:
            explicit Ground(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);
            ~Ground();


            void Update() override;

            std::vector<Graphics::Data::StandardVertex> GetVertices();

        protected:
            void OnAwake() override;
            void OnDestroy() override;

        private:
            int m_sizeX;
            int m_sizeY;

        private:
            // 描画の機能
            my::observer_ptr<Component::MeshRenderer> m_pMeshRenderer;
        };
    }  // namespace Object
}  // namespace Game
