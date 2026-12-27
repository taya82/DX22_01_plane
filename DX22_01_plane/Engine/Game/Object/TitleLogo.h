#pragma once

#include "UIObject.h"

namespace Game
{
    namespace Object
    {
        /// <summary>タイトルロゴとスタート案内を表示する。</summary>
        class TitleLogo : public UIObject
        {
            TYPE_INFO(TitleLogo, &UIObject::s_typeInfo);

        public:
            TitleLogo(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);

            void Update() override;

            void StartIntro();
            void FadeOut();
            void FadeIn();
            void Hide();

            [[nodiscard]] bool IsReady() const;
            [[nodiscard]] bool IsHidden() const;

        public:
            // --- セッター ---

            void SetTextures(std::shared_ptr<const Graphics::Assets::TextureAsset> logo,
                             std::shared_ptr<const Graphics::Assets::TextureAsset> startText);

        protected:
            void OnAwake() override;

        private:
            /// <summary>
            /// タイトルロゴの状態
            /// </summary>
            enum class State
            {
                Waiting,
                Intro,
                Ready,
                FadingOut,
                Hidden,
                FadingIn
            };

        private:
            State m_state;
            float m_logoPosY;
            float m_introTime;
            float m_startTextTime;
            float m_fadeTime;
            my::observer_ptr<Component::SpriteRenderer> m_logoRenderer;
            my::observer_ptr<Component::SpriteRenderer> m_startTextRenderer;

        private:
            void UpdateLogoPosition();
            void UpdateFade(float deltaTime);
            void SetAlpha(float alpha);
        };
    }  // namespace Object
}  // namespace Game
