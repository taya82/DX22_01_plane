#pragma once

#include "DrivingCourse.h"
#include "GameScene.h"

namespace Game
{
    namespace Object
    {
        class ResultUI;
        class StageManager;
        class TimeAttackCamera;
        class TimeAttackDisplay;
    }  // namespace Object

    namespace Scene
    {
        /// <summary>
        /// 砂漠のタイムアタック第1ステージ。配置と走行前後の演出を担当する
        /// </summary>
        class Stage01Scene : public GameScene
        {
            TYPE_INFO(Stage01Scene, &GameScene::s_typeInfo);

        public:
            Stage01Scene();

        protected:
            [[nodiscard]] bool OnLoadAsync() override;

        private:
            DrivingCourse::Objects m_course;
            my::observer_ptr<Object::StageManager> m_manager;
            my::observer_ptr<Object::TimeAttackCamera> m_camera;
            my::observer_ptr<Object::TimeAttackDisplay> m_display;
            my::observer_ptr<Object::ResultUI> m_resultUI;
            float m_startTime  = 0.0f;
            float m_finishTime = 0.0f;

        private:
            void OnInitialize() override;
            void OnUpdate() override;
            void UpdateFinish(float dt);
            void UpdateResultInput();
        };
    }  // namespace Scene
}  // namespace Game
