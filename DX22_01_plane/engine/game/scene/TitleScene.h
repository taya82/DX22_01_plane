#pragma once

#include "Engine/Common/TypeInfoMacro.h"
#include "GameScene.h"

namespace Game
{
    namespace Component
    {
        class SandDustRenderer;
    }  // namespace Component

    namespace Object
    {
        class StaticCar;
        class TitleLogo;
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
            my::observer_ptr<Object::TitleLogo> m_logo;
            my::observer_ptr<Object::StaticCar> m_titleCar;
            my::observer_ptr<Component::SandDustRenderer> m_landingDust;
            bool m_introStarted;

        private:
            void OnInitialize() override;
            void OnResume() override;

            void StartIntro();
        };
    }  // namespace Scene
}  // namespace Game
