//インクルード=================================================
#include "Stage01Scene.h"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <string_view>
#include <utility>

#include "Engine/Game/Data/SuspensionSettingsIO.h"
#include "Engine/Game/Object/Car.h"
#include "Engine/Game/Object/Goal.h"
#include "Engine/Game/Object/ResultUI.h"
#include "Engine/Game/Object/SpeedMeter.h"
#include "Engine/Game/Object/StageManager.h"
#include "Engine/Game/Object/TimeAttackCamera.h"
#include "Engine/Game/Object/TimeAttackDisplay.h"
#include "Engine/System/Scene/SceneFactory.h"
#include "SceneTypes.h"

// API
#include "Engine/API/AudioManagerAPI.h"
#include "Engine/API/InputManagerAPI.h"
#include "Engine/API/SceneManagerAPI.h"
#include "Engine/API/TimerAPI.h"

REGISTER_SCENE(Game::Scene::Stage01Scene);

namespace Game
{
    namespace Scene
    {
        namespace
        {
            constexpr char STAGE_LABEL[] = "STAGE 01";
            constexpr float COUNTDOWN    = DrivingCourse::COUNTDOWN_SECONDS;
            constexpr float FINISH_SHOT  = 2.5f;

            constexpr DirectX::SimpleMath::Vector3 START_POSITION {-645.0f, 373.83f, -245.0f};

            // 台地を北へ登り、右回りで折り返して南側のゴールへ向かう。
            const std::array<Object::CheckPoint::Placement, 20> CHECK_POINTS {{
                {{-641.47f, 373.81f, -145.0f}, 19.04f, 11.5f},  {{-588.73f, 374.06f, -49.0f}, 9.13f, 11.5f},
                {{-620.39f, 374.63f, 32.0f}, -34.8f, 11.5f},    {{-649.74f, 374.26f, 106.0f}, 5.03f, 11.5f},
                {{-599.75f, 373.29f, 200.0f}, 31.28f, 11.5f},   {{-583.14f, 373.1f, 254.0f}, -3.91f, 11.5f},
                {{-659.77f, 371.39f, 388.0f}, -11.48f, 11.5f},  {{-635.43f, 371.18f, 465.0f}, 33.11f, 11.5f},
                {{-600.0f, 372.07f, 545.0f}, 0.07f, 11.5f},     {{-580.78f, 374.12f, 619.75f}, 28.83f, 11.5f},
                {{-528.75f, 379.32f, 675.43f}, 57.3f, 11.5f},   {{-453.47f, 386.3f, 699.77f}, 86.87f, 11.5f},
                {{-375.99f, 389.98f, 683.79f}, 116.44f, 11.5f}, {{-316.48f, 389.9f, 631.65f}, 146.01f, 11.5f},
                {{-290.46f, 385.21f, 556.94f}, 175.58f, 11.5f}, {{-285.47f, 379.52f, 461.95f}, 167.49f, 11.5f},
                {{-266.08f, 375.84f, 371.95f}, 178.11f, 11.5f}, {{-296.22f, 373.67f, 271.95f}, -156.53f, 11.5f},
                {{-311.02f, 370.48f, 191.95f}, 173.51f, 11.5f}, {{-283.15f, 368.15f, 91.95f}, 166.29f, 11.5f},
            }};

            const Object::CheckPoint::Placement GOAL {{-278.0f, 369.6f, -28.05f}, 180.0f, 13.0f};
        }  // namespace

        /// <summary>
        /// シーンの名前を初期化
        /// </summary>
        Stage01Scene::Stage01Scene() :
            GameScene(STAGE01_SCENE)
        {}

        /// <summary>
        /// 非同期でロードする必要のあるアセットを読み込む
        /// </summary>
        /// <returns>ロードに成功したかどうか</returns>
        bool Stage01Scene::OnLoadAsync()
        {
            return DrivingCourse::LoadAssets(GetName()) && Object::CheckPoint::LoadAssets();
        }

        /// <summary>
        /// 走行環境を準備し、車とコース順のゲートを進行管理に渡す
        /// </summary>
        void Stage01Scene::OnInitialize()
        {
            API::Audio().StopAll();

            m_course = DrivingCourse::Create(*this, START_POSITION);
            if (!m_course.car || !m_course.speedMeter)
            {
                throw std::runtime_error("Failed to initialize Stage01 driving course");
            }

            const auto settings = Data::SuspensionSettingsIO::Load();
            m_course.car->ApplyTuningProfile(settings.collection.presets[settings.collection.activePresetIndex].profile);
            m_course.car->SetControlsEnabled(false);

            std::vector<my::observer_ptr<Object::CheckPoint>> gates;
            for (const auto& placement : CHECK_POINTS)
            {
                const auto name = "CheckPoint" + std::to_string(gates.size() + 1);
                auto gate       = AddGameObject<Object::CheckPoint>(name, Core::Layer::WORLD_OBJECT, placement);
                if (!gate)
                {
                    throw std::runtime_error("Failed to initialize " + name);
                }
                gates.emplace_back(gate);
            }

            const auto goal = AddGameObject<Object::Goal>("Goal", Core::Layer::WORLD_OBJECT, GOAL);
            if (!goal)
            {
                throw std::runtime_error("Failed to initialize Stage01 goal");
            }

            const auto target = m_course.car->GetTransform();
            m_manager         = AddGameObject<Object::StageManager>("StageManager", Core::Layer::SYSTEM, target, std::move(gates), goal);
            m_camera          = AddGameObject<Object::TimeAttackCamera>("MainCamera", Core::Layer::SYSTEM);
            if (!m_manager || !m_camera)
            {
                throw std::runtime_error("Failed to initialize Stage01 race");
            }
            m_camera->SetTarget(target);

            m_display = AddGameObject<Object::TimeAttackDisplay>("TimeAttackDisplay", Core::Layer::UI, STAGE_LABEL, *m_manager);
            if (!m_display)
            {
                throw std::runtime_error("Failed to initialize time attack display");
            }
            m_display->SetCountdown(COUNTDOWN);
        }

        /// <summary>
        /// ロード画面が外れてからカウントダウンし、GOと同時に操作と計測を有効にする
        /// </summary>
        void Stage01Scene::OnUpdate()
        {
            if (API::Scene().GetTransitionLoadHandle().pStatus)
            {
                return;
            }

            using State    = Object::StageManager::State;
            const float dt = API::Timer().GetDeltaTime();

            if (m_manager->GetState() == State::Finished)
            {
                UpdateFinish(dt);
                return;
            }

            if (API::Input().IsKeyTrigger(VK_BACK) || API::Input().IsButtonTrigger(XINPUT_B))
            {
                API::Scene().LoadScene(TITLE_SCENE, {LOAD_SCENE});
                return;
            }
            if (API::Input().IsKeyTrigger(VK_R) || API::Input().IsButtonTrigger(XINPUT_Y))
            {
                API::Scene().LoadScene(STAGE01_SCENE, {LOAD_SCENE});
                return;
            }

            if (m_manager->GetState() == State::Ready)
            {
                m_startTime = (std::min)(COUNTDOWN, m_startTime + dt);
                m_display->SetCountdown(COUNTDOWN - m_startTime);
                m_camera->SetStartProgress(m_startTime / COUNTDOWN);
                if (m_startTime >= COUNTDOWN)
                {
                    m_course.car->SetControlsEnabled(true);
                    m_manager->StartRace();
                }
            }
        }

        /// <summary>
        /// ゴール後は車を制動し、沿道のカットを見せてから結果を重ねる
        /// </summary>
        /// <param name="dt">デルタタイム</param>
        void Stage01Scene::UpdateFinish(float dt)
        {
            if (m_finishTime == 0.0f)
            {
                m_course.car->SetControlsEnabled(false);
                m_course.speedMeter->Deactivation();
            }

            m_finishTime += dt;
            m_camera->SetFinishTime(m_finishTime);

            if (m_resultUI)
            {
                UpdateResultInput();
                return;
            }

            // 沿道のカットを見せた後、走行HUDを確定タイムの表示に切り替える。
            if (m_finishTime >= FINISH_SHOT)
            {
                m_resultUI = AddGameObject<Object::ResultUI>("ResultUI", Core::Layer::UI, STAGE_LABEL, m_manager->GetTime());
                if (m_resultUI)
                {
                    m_display->Deactivation();
                    API::Audio().StopAll();
                }
            }
        }

        /// <summary>
        /// リザルト表示中の決定入力を受け取り、リトライまたはタイトルへの遷移を開始する
        /// </summary>
        void Stage01Scene::UpdateResultInput()
        {
            // 遷移が失敗してこのシーンに戻った場合も、結果を表示して再入力を受け付ける。
            m_resultUI->Activation();

            std::string_view destination;
            if (API::Input().IsKeyTrigger(VK_R) || API::Input().IsButtonTrigger(XINPUT_Y))
            {
                destination = STAGE01_SCENE;
            }
            else if (API::Input().IsKeyTrigger(VK_RETURN) || API::Input().IsButtonTrigger(XINPUT_A))
            {
                destination = TITLE_SCENE;
            }
            else
            {
                return;
            }

            const auto load = API::Scene().LoadScene(destination, {LOAD_SCENE});
            if (load.Get() != System::Scene::SceneLoadStatus::Failed)
            {
                m_resultUI->Deactivation();
            }
        }
    }  // namespace Scene
}  // namespace Game
