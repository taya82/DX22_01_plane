#pragma once

#include <string>

#include "GameScene.h"

namespace Game
{
    namespace Object
    {
        class PausePanel;
    }  // namespace Object

    namespace Scene
    {
        /// <summary>
        /// タイムアタックを停止したまま再開とシーン遷移を受け付ける
        /// </summary>
        class PauseScene : public GameScene
        {
            TYPE_INFO(PauseScene, &GameScene::s_typeInfo);

        public:
            PauseScene();

        private:
            my::observer_ptr<Object::PausePanel> m_panel;
            std::string m_stageName;
            float m_stageVolume = 0.0f;
            float m_windVolume  = 0.0f;
            bool m_fading       = false;

        private:
            [[nodiscard]] bool OnLoadAsync() override;
            void OnInitialize() override;
            void OnFinalize() override;
            void OnUpdate() override;
        };
    }  // namespace Scene
}  // namespace Game
