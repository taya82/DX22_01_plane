#pragma once

#include "UIObject.h"

#include <array>

namespace Game
{
    namespace Component
    {
        class Animator2D;
    }

    namespace Object
    {
        class LoadSceneObject : public UIObject
        {
            TYPE_INFO(LoadSceneObject, &UIObject::s_typeInfo);

        public:
            LoadSceneObject(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);

            void Update() override;
            [[nodiscard]] bool UpdateExitFade();
            [[nodiscard]] bool UpdateGameFadeIn();

        protected:
            void OnAwake() override;

        private:
            float m_fadeTime;
            float m_exitFadeTime;
            float m_gameFadeInTime;
            float m_groundScroll;
            my::observer_ptr<Component::SpriteRenderer> m_desertRenderer;
            std::array<my::observer_ptr<Component::SpriteRenderer>, 2> m_groundRenderers;
            std::array<my::observer_ptr<Component::SpriteRenderer>, 2> m_pebbleRenderers;
            my::observer_ptr<Component::SpriteRenderer> m_fadeRenderer;
            my::observer_ptr<Component::SpriteRenderer> m_dustRenderer;
            my::observer_ptr<Component::SpriteRenderer> m_carRenderer;
            my::observer_ptr<Component::SpriteRenderer> m_travelTextRenderer;
            my::observer_ptr<Component::Animator2D> m_dustAnimator;
            my::observer_ptr<Component::Animator2D> m_carAnimator;
            my::observer_ptr<Component::Animator2D> m_travelTextAnimator;

        private:
            void StartDriving();
            void SetLoadingSpritesVisible(bool visible);
            void UpdateSpriteLayout();
        };
    }  // namespace Object
}  // namespace Game
