#pragma once

#include <memory>
#include <my/observer_ptr.h>

#include "GameObject.h"
#include "engine/common/TypeInfoMacro.h"

namespace Graphics
{
    namespace Assets
    {
        class Sprite;
    }
}  // namespace Graphics

namespace Game
{
    namespace Component
    {
        class SpriteRenderer;
    }

    namespace Object
    {
        class LoadSceneObject : public GameObject
        {
            TYPE_INFO(LoadSceneObject, &GameObject::s_typeInfo);

        public:
            explicit LoadSceneObject(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);
            ~LoadSceneObject() override;

            void Update() override;

        protected:
            void OnAwake() override;
            void OnDestroy() override;

        private:
            std::unique_ptr<Graphics::Assets::Sprite> m_pSprite;
            my::observer_ptr<Component::SpriteRenderer> m_pSpriteRenderer;

            float m_fadeInTime;
        };
    }  // namespace Object
}  // namespace Game