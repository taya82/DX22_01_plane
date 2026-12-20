#pragma once

#include <string_view>

#include "Engine/Common/TypeInfoMacro.h"
#include "GameScene.h"

namespace Game
{
    namespace Component
    {
        class PerspectiveCamera;
        class SandDustRenderer;
    }  // namespace Component

    namespace Object
    {
        class StageSelectMenu;
        class TitleCar;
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
            /// <summary>
            /// 最初に表示する画面
            /// </summary>
            enum class StartScreen
            {
                Logo,         // ロゴの降下演出から始める
                StageSelect,  // ロゴを消した状態から始め、ステージ選択メニューを開く
            };

        protected:
            TitleScene(std::string_view sceneName, StartScreen startScreen);

            [[nodiscard]] bool OnLoadAsync() override;

        private:
            my::observer_ptr<Object::TitleLogo> m_logo;
            my::observer_ptr<Object::StageSelectMenu> m_menu;
            my::observer_ptr<Object::TitleCar> m_titleCar;
            my::observer_ptr<Component::PerspectiveCamera> m_titleCamera;
            my::observer_ptr<Component::SandDustRenderer> m_landingDust;
            StartScreen m_startScreen;
            bool m_introStarted;
            bool m_bgmFadeStarted = false;

        private:
            void OnInitialize() override;
            void OnUpdate() override;
            void OnResume() override;

            void StartIntro();
        };
    }  // namespace Scene
}  // namespace Game
