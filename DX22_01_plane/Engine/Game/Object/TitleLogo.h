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
            static const std::string TITLE_TEXT;
            static const std::string START_TEXT;

        public:
            TitleLogo(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);

            void Update() override;

            void StartIntro();
            void SetTransitionAlpha(float alpha);
            void Restore();

            [[nodiscard]] bool IsReady() const;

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
                Transition
            };

        private:
            State m_state;
            float m_logoPosY;
            float m_introTime;
            float m_startTextTime;
            my::observer_ptr<Component::SpriteRenderer> m_logoRenderer;
            my::observer_ptr<Component::SpriteRenderer> m_startTextRenderer;

        private:
            void UpdateLogoPosition();
        };
    }  // namespace Object
}  // namespace Game
