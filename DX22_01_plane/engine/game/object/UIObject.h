#pragma once

#include <memory>
#include <my/observer_ptr.h>
#include <string>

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
        class UIObject : public GameObject
        {
            TYPE_INFO(UIObject, &GameObject::s_typeInfo);

        public:
            UIObject(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);

            void Update() override;

            void DivideSprite(int sx, int sy);

            void SetTexture(const std::string& texPath);
            void SetFrame(int frame);

        protected:
            void OnAwake() override;
            void OnDestroy() override;

        private:
            std::unique_ptr<Graphics::Assets::Sprite> m_pSprite;
            my::observer_ptr<Component::SpriteRenderer> m_pSpriteRenderer;
        };
    }  // namespace Object
}  // namespace Game