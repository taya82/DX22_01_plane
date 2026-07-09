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

        private:
            std::unique_ptr<Graphics::Assets::Sprite> m_pSprite;
            my::observer_ptr<Component::SpriteRenderer> m_pSpriteRenderer;

        public:
            explicit UIObject(Core::Layer layer);
            ~UIObject() override;

            void Initialize() override;
            void Finalize() override;

            void Update() override;

            void DivideSprite(int sx, int sy);

            void SetTexture(const std::string& texPath);
            void SetFrame(int frame);
        };
    }  // namespace Object
}  // namespace Game