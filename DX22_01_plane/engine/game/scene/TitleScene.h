#pragma once

#include "Engine/Common/TypeInfoMacro.h"
#include "GameScene.h"

namespace Game
{
    namespace Component
    {
        class SandDustRenderer;
        class SpriteRenderer;
    }  // namespace Component

    namespace Object
    {
        class StaticCar;
        class UIObject;
    }  // namespace Object

    namespace Scene
    {
        class TitleScene : public GameScene
        {
            TYPE_INFO(TitleScene, &GameScene::s_typeInfo);

        public:
            TitleScene();

        protected:
            [[nodiscard]] bool OnLoadAsync() override;

        private:
            enum class StartState
            {
                WaitingForInput,
                WaitingForLoad,
                Loading
            };

            float m_logoPosY;
            bool m_isLogoMoving;
            float m_logoMoveCount;
            my::observer_ptr<Object::UIObject> m_logo;
            my::observer_ptr<Component::SpriteRenderer> m_startTextRenderer;
            float m_startTextTime;
            StartState m_startState;
            float m_loadWaitTime;

            my::observer_ptr<Object::StaticCar> m_titleCar;
            my::observer_ptr<Component::SandDustRenderer> m_landingDust;
            bool m_introStarted;

        private:
            void OnInitialize() override;

            void OnUpdate() override;
            void OnResume() override;

            void StartIntro();
        };
    }  // namespace Scene
}  // namespace Game
