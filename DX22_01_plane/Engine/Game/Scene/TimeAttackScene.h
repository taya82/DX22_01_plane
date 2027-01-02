#pragma once

#include <memory>
#include <span>
#include <string_view>

#include "DrivingCourse.h"
#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Game/Object/CheckPoint.h"
#include "Engine/Game/Object/TimeAttackCamera.h"
#include "GameScene.h"

namespace Graphics::Assets
{
    class Texture;
}

namespace Game
{
    namespace Object
    {
        class PauseButton;
        class ResultUI;
        class StageManager;
        class StageSelectMenu;
        class TimeAttackDisplay;
    }  // namespace Object

    namespace Scene
    {
        /// <summary>
        /// 砂漠のタイムアタックに共通するカウントダウン、計測、リザルトを管理する
        /// </summary>
        class TimeAttackScene : public GameScene
        {
            TYPE_INFO(TimeAttackScene, &GameScene::s_typeInfo);

        public:
            [[nodiscard]] bool IsRunning() const;

        protected:
            /// <summary>
            /// ステージ固有の開始姿勢、通過順のゲート、スタート演出
            /// </summary>
            struct Layout
            {
                const char* stageLabel;
                Common::Math::Vector3 startPosition;
                float startYaw;  // +Z方向を0度とする
                std::span<const Object::CheckPoint::Placement> checkPoints;
                Object::CheckPoint::Placement goal;
                Object::TimeAttackCamera::StartShot startShot;
            };

        protected:
            TimeAttackScene(std::string_view name, const Layout& layout);

            [[nodiscard]] bool OnLoadAsync() override;

        private:
            const Layout m_layout;
            DrivingCourse::Objects m_course;
            my::observer_ptr<Object::StageManager> m_manager;
            my::observer_ptr<Object::TimeAttackCamera> m_camera;
            my::observer_ptr<Object::TimeAttackDisplay> m_display;
            my::observer_ptr<Object::PauseButton> m_pauseButton;
            my::observer_ptr<Object::ResultUI> m_resultUI;
            my::observer_ptr<Object::StageSelectMenu> m_menu;
            std::shared_ptr<const Graphics::Assets::Texture> m_newRecordTexture;
            float m_startTime      = 0.0f;
            float m_finishTime     = 0.0f;
            bool m_isNewRecord     = false;
            bool m_windPlaying     = false;
            bool m_stageBgmPlaying = false;
            bool m_resultBgmFading = false;

        private:
            void OnInitialize() override;
            void OnUpdate() override;
            void RecoverCar();
            void UpdateFinish(float dt);
            void UpdateResultInput();
            void FadeOutResultBgm();
        };
    }  // namespace Scene
}  // namespace Game
