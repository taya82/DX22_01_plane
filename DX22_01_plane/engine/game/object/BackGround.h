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
        class BackGround : public GameObject
        {
            TYPE_INFO(BackGround, &GameObject::s_typeInfo);

        public:
            explicit BackGround(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);
            ~BackGround() override;


            void Update() override;

            void SetTexture(const std::string& texPath);

        protected:
            void OnAwake() override;
            void OnDestroy() override;

        private:
            std::unique_ptr<Graphics::Assets::Sprite> m_pSprite;
            my::observer_ptr<Component::SpriteRenderer> m_pSpriteRenderer;
        };
    }  // namespace Object
}  // namespace Game