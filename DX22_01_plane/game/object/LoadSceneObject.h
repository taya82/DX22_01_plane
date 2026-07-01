#pragma once

#include <memory>
#include <my/observer_ptr.h>

#include "GameObject.h"

// 前方宣言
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
        private:
            std::unique_ptr<Graphics::Assets::Sprite> m_pSprite;
            my::observer_ptr<Component::SpriteRenderer> m_pSpriteRenderer;

        public:
            explicit LoadSceneObject(Core::Layer layer);
            ~LoadSceneObject() override;

            void Initialize() override;
            void Finalize() override;

            void Update() override;
        };
    }  // namespace Object
}  // namespace Game