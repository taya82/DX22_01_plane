#pragma once

#include <deque>
#include <my/observer_ptr.h>

#include "DrivingCourse.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/Data/RecoveryPoint.h"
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
            /// <summary>
            /// 安全に走行できた時刻と、その地点での車の向き
            /// </summary>
            struct RecoveryRecord
            {
                float time;
                Data::RecoveryPoint point;
            };

        private:
            my::observer_ptr<Object::TimeAttackCamera> m_camera;
            my::observer_ptr<Object::TimeAttackDisplay> m_display;
            my::observer_ptr<Object::SuspensionTuningPanel> m_panel;
            my::observer_ptr<Object::FreeRunReturnPanel> m_returnPanel;
            DrivingCourse::Objects m_course;
            float m_startTime      = 0.0f;
            float m_driveTime      = 0.0f;
            float m_nextRecordTime = 0.0f;
            std::deque<RecoveryRecord> m_recoveryHistory;

        private:
            void OnInitialize() override;
            void OnUpdate() override;
            void RecordRecoveryPoint(float dt);
            void RecoverCar();
        };
    }  // namespace Scene
}  // namespace Game
