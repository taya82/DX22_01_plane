#pragma once

#include <my/observer_ptr.h>

#include "DrivingCourse.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "GameScene.h"

namespace Game
{
    namespace Object
    {
        class Car;
        class FreeRunReturnPanel;
        class TimeAttackCamera;
        class TimeAttackDisplay;
        class SuspensionTuningPanel;
    }  // namespace Object

    namespace Scene
    {
        class FreeRunScene : public GameScene
        {
            TYPE_INFO(FreeRunScene, &GameScene::s_typeInfo);

        public:
            FreeRunScene();

        protected:
            [[nodiscard]] bool OnLoadAsync() override;

        private:
            my::observer_ptr<Object::TimeAttackCamera> m_camera;
            my::observer_ptr<Object::TimeAttackDisplay> m_display;
            my::observer_ptr<Object::SuspensionTuningPanel> m_panel;
            my::observer_ptr<Object::FreeRunReturnPanel> m_returnPanel;
            DrivingCourse::Objects m_course;
            float m_startTime = 0.0f;

        private:
            void OnInitialize() override;
            void OnUpdate() override;
        };
    }  // namespace Scene
}  // namespace Game
