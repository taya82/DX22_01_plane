#pragma once

#include <array>

#include "UIObject.h"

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
            /// <summary>
            /// ロード画面で使用するテクスチャをまとめた構造体
            /// </summary>
            struct Textures
            {
                std::shared_ptr<const Graphics::Assets::Texture> background;
                std::shared_ptr<const Graphics::Assets::Texture> ground;
                std::shared_ptr<const Graphics::Assets::Texture> pebbles;
                std::shared_ptr<const Graphics::Assets::Texture> dust;
                std::shared_ptr<const Graphics::Assets::Texture> car;
                std::shared_ptr<const Graphics::Assets::Texture> travelText;
            };

        public:
            LoadSceneObject(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);

            void Update() override;
            [[nodiscard]] bool UpdateExitFade();
            [[nodiscard]] bool UpdateGameFadeIn();

        public:
            // --- ゲッター ---

            [[nodiscard]] float GetSourceFadeProgress() const;

            // --- セッター ---

            void SetTextures(const Textures& textures);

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
