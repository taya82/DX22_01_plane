//インクルード=================================================
#include "TimeAttackScene.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "Engine/Game/Data/SuspensionSettingsIO.h"
#include "Engine/Game/Object/Car.h"
#include "Engine/Game/Object/Goal.h"
#include "Engine/Game/Object/PauseButton.h"
#include "Engine/Game/Object/ResultUI.h"
#include "Engine/Game/Object/SpeedMeter.h"
#include "Engine/Game/Object/StageManager.h"
#include "Engine/Game/Object/StageSelectMenu.h"
#include "Engine/Game/Object/TimeAttackCamera.h"
#include "Engine/Game/Object/TimeAttackDisplay.h"
#include "Engine/Graphics/Assets/AssetLoader.h"
#include "Engine/System/Debug/Logger.h"
#include "SceneTypes.h"

// API
#include "Engine/API/AudioManagerAPI.h"
#include "Engine/API/InputManagerAPI.h"
#include "Engine/API/SceneManagerAPI.h"
#include "Engine/API/TimerAPI.h"

namespace Game
{
    namespace Scene
    {
        namespace
        {
            constexpr float COUNTDOWN                   = DrivingCourse::COUNTDOWN_SECONDS;
            constexpr float FINISH_SHOT                 = 2.5f;
            constexpr float STAGE_BGM_FADE_SECONDS      = 2.5f;
            constexpr float TRANSITION_BGM_FADE_SECONDS = 1.0f;
        }  // namespace

        /// <summary>
        /// ステージの配置とスタート演出を保持する
        /// </summary>
        /// <param name="name">シーン名</param>
        /// <param name="layout">車とゲートの初期配置、表示名、スタート演出</param>
        TimeAttackScene::TimeAttackScene(std::string_view name, const Layout& layout) :
            GameScene(name),
            m_layout(layout)
        {}

        /// <summary>
        /// ポーズの追加が完了するまでにゴールしていないか確認する
        /// </summary>
        /// <returns>タイム計測中かどうか</returns>
        bool TimeAttackScene::IsRunning() const
        {
            return m_manager && m_manager->GetState() == Object::StageManager::State::Running;
        }

        /// <summary>
        /// 非同期でロードする必要のあるアセットを読み込む
        /// </summary>
        /// <returns>ロードに成功したかどうか</returns>
        bool TimeAttackScene::OnLoadAsync()
        {
            for (const auto& path : Object::StageSelectMenu::RESULT_MENU_SPRITES)
            {
                if (!Graphics::Assets::PreloadTexture(path))
                {
                    System::Debug::Logger::Warn("Failed to preload required asset in ", GetName(), ": ", path);
                    return false;
                }
            }
            return DrivingCourse::LoadAssets(GetName()) && Object::CheckPoint::LoadAssets()
                   && Graphics::Assets::PreloadTexture(Object::TimeAttackDisplay::FINISH_TEXTURE);
        }

        /// <summary>
        /// 走行環境を準備し、車とコース順のゲートを進行管理に渡す
        /// </summary>
        void TimeAttackScene::OnInitialize()
        {
            API::Audio().StopAll();

            m_course = DrivingCourse::Create(*this, m_layout.startPosition, m_layout.startYaw);
            if (!m_course.car || !m_course.speedMeter)
            {
                throw std::runtime_error("Failed to initialize " + GetName() + " driving course");
            }

            const auto settings = Data::SuspensionSettingsIO::Load();
            m_course.car->ApplyTuningProfile(settings.collection.presets[settings.collection.activePresetIndex].profile);
            m_course.car->SetControlsEnabled(false);

            std::vector<my::observer_ptr<Object::CheckPoint>> gates;
            gates.reserve(m_layout.checkPoints.size());
            for (const auto& placement : m_layout.checkPoints)
            {
                const auto name = "CheckPoint" + std::to_string(gates.size() + 1);
                auto gate       = AddGameObject<Object::CheckPoint>(name, Core::Layer::WORLD_OBJECT, placement);
                if (!gate)
                {
                    throw std::runtime_error("Failed to initialize " + name);
                }
                gates.emplace_back(gate);
            }

            const auto goal = AddGameObject<Object::Goal>("Goal", Core::Layer::WORLD_OBJECT, m_layout.goal);
            if (!goal)
            {
                throw std::runtime_error("Failed to initialize " + GetName() + " goal");
            }

            const auto target = m_course.car->GetTransform();
            m_manager         = AddGameObject<Object::StageManager>("StageManager", Core::Layer::SYSTEM, target, std::move(gates), goal);
            m_camera          = AddGameObject<Object::TimeAttackCamera>("MainCamera", Core::Layer::SYSTEM, m_layout.startShot);
            if (!m_manager || !m_camera)
            {
                throw std::runtime_error("Failed to initialize " + GetName() + " race");
            }
            m_camera->SetTarget(target);

            m_display = AddGameObject<Object::TimeAttackDisplay>("TimeAttackDisplay", Core::Layer::UI, m_layout.stageLabel, *m_manager);
            if (!m_display)
            {
                throw std::runtime_error("Failed to initialize time attack display");
            }
            m_display->SetCountdown(COUNTDOWN);

            m_pauseButton = AddGameObject<Object::PauseButton>("PauseButton", Core::Layer::UI);
            if (!m_pauseButton)
            {
                throw std::runtime_error("Failed to initialize pause button");
            }
            m_pauseButton->Deactivation();

            m_menu = AddGameObject<Object::StageSelectMenu>("StageSelectMenu", Core::Layer::UI, Object::StageSelectMenu::Screen::Result);
            if (!m_menu)
            {
                throw std::runtime_error("Failed to initialize result stage selection");
            }
            m_menu->SetOnCancel(
                [this]()
                {
                    const auto load = API::Scene().LoadScene(TITLE_SCENE, {LOAD_SCENE});
                    if (load.Get() != System::Scene::SceneLoadStatus::Failed)
                    {
                        FadeOutResultBgm();
                    }
                });
        }

        /// <summary>
        /// ロード画面が外れてからカウントダウンし、GOと同時に操作と計測を有効にする
        /// </summary>
        void TimeAttackScene::OnUpdate()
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

            // 環境音はカウントダウンから流し、遷移失敗で戻った場合も再開する。
            if (!m_windPlaying)
            {
                API::Audio().Play("DesertWindSE");
                m_windPlaying = true;
            }

            // ロード失敗で走行に戻った場合は、風切りとステージBGMを再開する。
            if (IsRunning() && !m_stageBgmPlaying)
            {
                API::Audio().Play("WindSpeedSE");
                API::Audio().Play("StageBGM");
                m_stageBgmPlaying = true;
            }

            const bool title = API::Input().IsKeyTrigger(VK_BACK) || API::Input().IsButtonTrigger(XINPUT_B);
            const bool retry = API::Input().IsKeyTrigger(VK_R) || API::Input().IsButtonTrigger(XINPUT_Y);
            if (title || retry)
            {
                const auto load = API::Scene().LoadScene(title ? TITLE_SCENE : std::string_view(GetName()), {LOAD_SCENE});
                if (load.Get() != System::Scene::SceneLoadStatus::Failed)
                {
                    API::Audio().Play(title ? "UiBackSE" : "UiConfirmSE");
                    API::Audio().FadeOut("DesertWindSE", TRANSITION_BGM_FADE_SECONDS);
                    m_windPlaying = false;
                    if (m_stageBgmPlaying)
                    {
                        API::Audio().FadeOut("WindSpeedSE", TRANSITION_BGM_FADE_SECONDS);
                        API::Audio().FadeOut("StageBGM", TRANSITION_BGM_FADE_SECONDS);
                        m_stageBgmPlaying = false;
                    }
                }
                return;
            }

            if (m_manager->GetState() == State::Ready)
            {
                m_startTime = (std::min)(COUNTDOWN, m_startTime + dt);
                m_display->SetCountdown(COUNTDOWN - m_startTime);
                m_camera->SetStartProgress(m_startTime / COUNTDOWN);
                if (m_startTime >= COUNTDOWN)
                {
                    m_course.speedMeter->Activation();
                    m_pauseButton->Activation();
                    m_course.car->SetControlsEnabled(true);
                    m_manager->StartRace();
                    API::Audio().SetVolume("WindSpeedSE", 0.0f);
                    API::Audio().Play("WindSpeedSE");
                    API::Audio().Play("StageBGM");
                    m_stageBgmPlaying = true;
                }
            }
        }

        /// <summary>
        /// ゴール後は車を制動し、沿道のカットを見せてから結果を重ねる
        /// </summary>
        /// <param name="dt">デルタタイム</param>
        void TimeAttackScene::UpdateFinish(float dt)
        {
            if (m_finishTime == 0.0f)
            {
                API::Audio().FadeOut("DesertWindSE", FINISH_SHOT);
                API::Audio().FadeOut("WindSpeedSE", FINISH_SHOT);
                m_windPlaying = false;
                if (m_stageBgmPlaying)
                {
                    API::Audio().FadeOut("StageBGM", STAGE_BGM_FADE_SECONDS);
                    m_stageBgmPlaying = false;
                }
                m_course.car->SetControlsEnabled(false);
                m_course.speedMeter->Deactivation();
                m_pauseButton->Deactivation();
            }

            m_finishTime += dt;
            m_camera->SetFinishTime(m_finishTime);
            m_display->SetFinishProgress(std::clamp(m_finishTime / FINISH_SHOT, 0.0f, 1.0f));

            if (m_resultUI)
            {
                UpdateResultInput();
                return;
            }

            // 沿道のカットを見せた後、走行HUDを確定タイムの表示に切り替える。
            if (m_finishTime >= FINISH_SHOT)
            {
                m_resultUI = AddGameObject<Object::ResultUI>("ResultUI", Core::Layer::UI, m_layout.stageLabel, m_manager->GetTime());
                if (m_resultUI)
                {
                    m_display->Deactivation();
                    API::Audio().StopAll();
                    API::Audio().Play("ResultBGM");
                    API::Audio().Play("ResultTimeSE");
                }
            }
        }

        /// <summary>
        /// 確定タイムの表示中にリトライするか、ステージ選択メニューを開く
        /// </summary>
        void TimeAttackScene::UpdateResultInput()
        {
            using MenuState = Object::StageSelectMenu::State;
            const auto state = m_menu->GetState();
            if (state == MenuState::Loading)
            {
                FadeOutResultBgm();
                return;
            }
            // ロード失敗でリザルトや選択メニューに戻った場合は、BGMも再開する。
            if (m_resultBgmFading)
            {
                API::Audio().Play("ResultBGM");
                m_resultBgmFading = false;
            }
            if (state != MenuState::Closed)
            {
                return;
            }

            // 遷移が失敗してこのシーンに戻った場合も、結果を表示して再入力を受け付ける。
            m_resultUI->Activation();

            if (API::Input().IsKeyTrigger(VK_R) || API::Input().IsButtonTrigger(XINPUT_Y))
            {
                const auto load = API::Scene().LoadScene(GetName(), {LOAD_SCENE});
                if (load.Get() != System::Scene::SceneLoadStatus::Failed)
                {
                    API::Audio().Play("UiConfirmSE");
                    FadeOutResultBgm();
                    m_resultUI->Deactivation();
                }
            }
            else if (API::Input().IsKeyTrigger(VK_RETURN) || API::Input().IsButtonTrigger(XINPUT_A))
            {
                m_menu->Open();
                if (m_menu->GetState() == Object::StageSelectMenu::State::Opening)
                {
                    API::Audio().Play("UiConfirmSE");
                    m_resultUI->Deactivation();
                }
            }
        }

        /// <summary>
        /// リザルトのBGMをフェードアウトする
        /// </summary>
        void TimeAttackScene::FadeOutResultBgm()
        {
            if (!m_resultBgmFading)
            {
                API::Audio().FadeOut("ResultBGM", TRANSITION_BGM_FADE_SECONDS);
                m_resultBgmFading = true;
            }
        }
    }  // namespace Scene
}  // namespace Game
