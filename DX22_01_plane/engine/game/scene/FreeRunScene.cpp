//インクルード=================================================
#include "FreeRunScene.h"

#include <algorithm>
#include <stdexcept>

#include "DrivingCourse.h"
#include "Engine/Game/Object/Car.h"
#include "Engine/Game/Object/FreeRunReturnPanel.h"
#include "Engine/Game/Object/SpeedMeter.h"
#include "Engine/Game/Object/SuspensionTuningPanel.h"
#include "Engine/Game/Object/TimeAttackCamera.h"
#include "Engine/Game/Object/TimeAttackDisplay.h"
#include "Engine/Graphics/Assets/AssetLoader.h"
#include "Engine/System/Scene/SceneFactory.h"
#include "SceneTypes.h"
#include "UIAssets.h"

// API
#include "Engine/API/AudioManagerAPI.h"
#include "Engine/API/InputManagerAPI.h"
#include "Engine/API/SceneManagerAPI.h"
#include "Engine/API/TimerAPI.h"

// シーンをファクトリーに登録
REGISTER_SCENE(Game::Scene::FreeRunScene);

namespace Game
{
    namespace Scene
    {
        namespace
        {
            // 北東の盆地から正面の小砂丘へ向いて発進する。
            constexpr DirectX::SimpleMath::Vector3 START_POSITION {1330.0f, 63.38f, 1370.0f};

            constexpr float COUNTDOWN = DrivingCourse::COUNTDOWN_SECONDS;
        }  // namespace

        /// <summary>
        /// シーンの名前を初期化
        /// </summary>
        FreeRunScene::FreeRunScene() :
            GameScene(FREE_RUN_SCENE)
        {}

        /// <summary>
        /// 非同期でロードする必要のあるアセットを読み込む
        /// </summary>
        /// <returns>ロードに成功したかどうか</returns>
        bool FreeRunScene::OnLoadAsync()
        {
            return DrivingCourse::LoadAssets(GetName());
        }

        /// <summary>
        /// フリー走行に必要なコース、車、サスペンション調整と復帰確認のUIを初期化する
        /// </summary>
        void FreeRunScene::OnInitialize()
        {
            API::Audio().StopAll();
            m_course = DrivingCourse::Create(*this, START_POSITION);
            m_camera = AddGameObject<Object::TimeAttackCamera>("TimeAttackCamera", Core::Layer::SYSTEM);
            if (!m_course.car || !m_camera)
            {
                throw std::runtime_error("Failed to initialize free run start");
            }
            m_startTime = 0.0f;
            m_course.car->SetControlsEnabled(false);
            m_camera->SetTarget(m_course.car->GetTransform());

            m_panel = m_container.AddGameObject<Object::SuspensionTuningPanel>("SuspensionTuningPanel", Core::Layer::UI, this);
            if (m_panel)
            {
                m_panel->SetTarget(m_course.car);
                m_panel->Deactivation();
            }

            m_display = AddGameObject<Object::TimeAttackDisplay>("TimeAttackDisplay", Core::Layer::UI);
            if (!m_display)
            {
                throw std::runtime_error("Failed to initialize free run countdown");
            }
            UIAssets::SetShaders(*m_display);
            m_display->SetTextures(Graphics::Assets::GetLoadedTexture(UIAssets::COUNTDOWN_TEXTURE),
                                   Graphics::Assets::GetLoadedTexture(UIAssets::GO_TEXTURE));
            m_display->SetCountdown(COUNTDOWN);

            m_returnPanel = AddGameObject<Object::FreeRunReturnPanel>("FreeRunReturnPanel", Core::Layer::UI);
            if (!m_returnPanel)
            {
                throw std::runtime_error("Failed to initialize free run return panel");
            }
            m_returnPanel->SetTarget(m_course.car);
            m_returnPanel->Deactivation();
        }

        /// <summary>
        /// 車のリセット入力と走行開始のカウントダウンを処理する
        /// </summary>
        void FreeRunScene::OnUpdate()
        {
            if (API::Scene().GetTransitionLoadHandle().pStatus)
            {
                return;
            }

            if (m_course.car && API::Input().IsKeyTrigger(VK_O))
            {
                m_course.car->ResetVehiclePose();
            }

            const float dt = API::Timer().GetDeltaTime();
            if (m_startTime < COUNTDOWN)
            {
                // ロード画面が外れ、カウントダウンが進み始めるときに一度だけ流す。
                if (m_startTime == 0.0f && dt > 0.0f)
                {
                    API::Audio().Play("DesertWindSE");
                    m_course.car->StartDrivingSounds();
                }
                m_startTime = (std::min)(COUNTDOWN, m_startTime + dt);
                m_display->SetCountdown(COUNTDOWN - m_startTime);
                m_camera->SetStartProgress(m_startTime / COUNTDOWN);
                if (m_startTime >= COUNTDOWN)
                {
                    m_course.speedMeter->Activation();
                    m_panel->Activation();
                    m_returnPanel->Activation();
                    m_course.car->SetControlsEnabled(true);
                    API::Audio().Play("FreeRunBGM");
                }
            }
            else if (m_display->IsActive())
            {
                m_startTime += dt;
                m_display->SetCountdown(COUNTDOWN - m_startTime);
                if (m_startTime >= COUNTDOWN + Object::TimeAttackDisplay::GO_SECONDS)
                {
                    m_display->Deactivation();
                }
            }
        }
    }  // namespace Scene
}  // namespace Game
