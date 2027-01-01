//インクルード=================================================
#include "FreeRunScene.h"

#include <algorithm>
#include <stdexcept>

#include "DrivingCourse.h"
#include "Engine/Game/Component/CarAudio.h"
#include "Engine/Game/Component/CarRecovery.h"
#include "Engine/Game/Component/Transform.h"
#include "Engine/Game/Data/SoundRegistry.h"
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

            constexpr float COUNTDOWN       = DrivingCourse::COUNTDOWN_SECONDS;
            constexpr float RECORD_INTERVAL = 1.0f;  // 復帰地点の記録間隔 [s]
            constexpr float REWIND_SECONDS  = 3.0f;  // 最後に安全に走行できた時点から戻る時間 [s]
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
            Data::SoundRegistry::PreloadFreeRun();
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
            m_startTime      = 0.0f;
            m_driveTime      = 0.0f;
            m_nextRecordTime = 0.0f;
            m_recoveryHistory.clear();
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
            m_returnPanel->SetTarget(m_course.car->FindComponent<Component::CarAudio>());
            m_returnPanel->Deactivation();
        }

        /// <summary>
        /// カウントダウン後に車の復帰判定と安全な地点の記録を開始する
        /// </summary>
        void FreeRunScene::OnUpdate()
        {
            if (API::Scene().GetTransitionLoadHandle().pStatus)
            {
                return;
            }

            const float dt = API::Timer().GetDeltaTime();
            if (m_startTime < COUNTDOWN)
            {
                // ロード画面が外れ、カウントダウンが進み始めるときに一度だけ流す。
                if (m_startTime == 0.0f && dt > 0.0f)
                {
                    API::Audio().Play("DesertWindSE");
                    if (auto audio = m_course.car->FindComponent<Component::CarAudio>())
                    {
                        audio->StartDrivingSounds();
                    }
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
                return;
            }

            if (m_display->IsActive())
            {
                m_startTime += dt;
                m_display->SetCountdown(COUNTDOWN - m_startTime);
                if (m_startTime >= COUNTDOWN + Object::TimeAttackDisplay::GO_SECONDS)
                {
                    m_display->Deactivation();
                }
            }

            if (m_course.recovery->UpdateRecovery(dt))
            {
                RecoverCar();
            }
            else
            {
                RecordRecoveryPoint(dt);
            }
        }

        /// <summary>
        /// 接地して走行中の地点を記録する。停止、ジャンプ、横転中は履歴を進めない
        /// </summary>
        /// <param name="dt">デルタタイム [s]</param>
        void FreeRunScene::RecordRecoveryPoint(float dt)
        {
            constexpr float MIN_UP    = 0.85f;
            constexpr float MIN_SPEED = 1.0f;  // 停車中に同じ地点で履歴を埋めないための最低速度 [m/s]
            m_driveTime += dt;
            if (m_driveTime < m_nextRecordTime || m_course.recovery->GetHoldProgress() > 0.0f)
            {
                return;
            }

            const auto transform = m_course.car->GetTransform();
            if (transform->GetUp().y < MIN_UP || m_course.car->CountGroundedWheels() < 3 || m_course.car->CalculatePlanarSpeedMps() < MIN_SPEED)
            {
                return;
            }

            m_nextRecordTime = m_driveTime + RECORD_INTERVAL;
            const auto point = m_course.recovery->FindGroundPoint(transform->GetPosition(), transform->GetRotation().y);
            if (!point)
            {
                return;
            }

            // 新しい安全地点を記録できたときだけ古い履歴を捨て、転覆後の待ち時間で復帰先が変わらないようにする。
            m_recoveryHistory.push_back({m_driveTime, *point});
            while (m_driveTime - m_recoveryHistory.front().time > REWIND_SECONDS + RECORD_INTERVAL * 0.5f)
            {
                m_recoveryHistory.pop_front();
            }
        }

        /// <summary>
        /// 約3秒前の走行地点に戻り、そこから先の履歴を破棄する。記録がなければ初期位置に戻す
        /// </summary>
        void FreeRunScene::RecoverCar()
        {
            if (m_recoveryHistory.empty())
            {
                m_course.car->ResetVehiclePose();
            }
            else
            {
                const auto point = m_recoveryHistory.front().point;
                m_course.car->ResetVehiclePose(point.position, point.yaw);
                m_recoveryHistory.clear();
                m_recoveryHistory.push_back({m_driveTime, point});
            }

            if (auto audio = m_course.car->FindComponent<Component::CarAudio>())
            {
                audio->ResetDrivingSounds();
            }

            m_nextRecordTime = m_driveTime + RECORD_INTERVAL;
            m_camera->SetTarget(m_course.car->GetTransform());
        }
    }  // namespace Scene
}  // namespace Game
