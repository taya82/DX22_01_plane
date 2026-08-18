//インクルード=================================================
#include "FreeRunScene.h"

#include <sstream>

#include "SceneFactory.h"
#include "SceneTypes.h"
#include "engine/System/Debug/DebugUI.h"
#include "engine/game/component/Camera.h"
#include "engine/game/component/Renderer.h"
#include "engine/game/component/SuspensionComponent.h"
#include "engine/game/component/Transform.h"
#include "engine/game/data/SuspensionSettingsIO.h"
#include "engine/game/object/Car.h"
#include "engine/game/object/GameObjectContainer.h"
#include "engine/game/object/Ground.h"
#include "engine/game/object/MainCamera.h"
#include "engine/game/object/SunLight.h"
#include "engine/game/object/UICamera.h"

// API
#include "engine/api/AudioManagerAPI.h"
#include "engine/api/InputManagerAPI.h"
#include "engine/api/SceneManagerAPI.h"
#include "engine/api/TimerAPI.h"

#include "engine/utility/imgui/imgui.h"

// シーンをファクトリーに登録
REGISTER_SCENE(Game::Scene::FreeRunScene);

using GameObjectContainer = Game::Object::GameObjectContainer;
using ObjectArrays        = GameObjectContainer::ObjectArrays;
namespace Math            = DirectX::SimpleMath;

namespace Game
{
    /// <summary>
    /// シーンの名前を初期化
    /// </summary>
    namespace Scene
    {
        namespace
        {
            bool g_isDefaultCamera = false;
        }

        FreeRunScene::FreeRunScene() :
            BaseScene(FREE_RUN_SCENE)
        {}

        /// <summary>
        /// ゲームシーンの初期化
        /// </summary>
        void FreeRunScene::OnInitialize()
        {
            API::Audio().StopAll();

            {
                auto lightObj = m_container.AddGameObject<Object::SunLight>("SunLight", Core::Layer::WORLD_OBJECT);
                if (lightObj)
                {
                    lightObj->Initialize();
                    lightObj->Activation();
                }
            }

            {
                auto ground = m_container.AddGameObject<Object::Ground>("ground", Core::Layer::WORLD_OBJECT);
                ground->Initialize();
                ground->Activation();
            }

            auto ball = m_container.AddGameObject<Object::Car>("ball", Core::Layer::WORLD_OBJECT);
            ball->Initialize();
            m_pSuspension = ball->FindComponent<Component::SuspensionComponent>();
            LoadSuspensionSettings();
            ball->Activation();
            ball->SetState(0);

            {
                // MainCamera
                my::observer_ptr<Object::MainCamera> mainCam =
                    m_container.AddGameObject<Object::MainCamera>("MainCamera", Core::Layer::SYSTEM);
                if (mainCam)
                {
                    mainCam->Initialize();
                    mainCam->Activation();
                    mainCam->SetTarget(ball->transform());  // カメラのターゲットを車に設定
                    m_cameras["car"] = mainCam->FindComponent<Component::Camera>();
                }

                // UICamera
                my::observer_ptr<Object::UICamera> uiCam =
                    m_container.AddGameObject<Object::UICamera>("UICamera", Core::Layer::SYSTEM);
                if (uiCam)
                {
                    uiCam->Initialize();
                    uiCam->Activation();
                    m_cameras["ui"] = uiCam->FindComponent<Component::Camera>();
                }
            }

            // フリー走行のゲーム機能として、Releaseビルドでも調整UIを登録する。
            m_tuningUIName = "Free Run Suspension Tuning";
            System::Debug::DebugUI::RegisterDebugFunction(m_tuningUIName,
                                                          [this]()
                                                          {
                                                              DrawSuspensionTuningUI();
                                                          });
        }

        /// <summary>
        /// ゲームシーンの終了処理
        /// </summary>
        void FreeRunScene::OnFinalize()
        {
            if (!m_tuningUIName.empty())
            {
                System::Debug::DebugUI::UnregisterDebugFunction(m_tuningUIName);
                m_tuningUIName.clear();
            }

            m_pSuspension.reset();
        }

        /// <summary>
        /// ゲームシーンの更新処理
        /// </summary>
        void FreeRunScene::OnUpdate()
        {
            if (m_startTimeAttack)
            {
                m_startTimeAttack = false;
                API::Scene().ChangeScene(GAME_SCENE, {LOAD_SCENE});
                return;
            }

            if (API::Input().GetKeyTrigger(VK_RETURN))
            {
                API::Scene().ChangeScene(TITLE_SCENE, {LOAD_SCENE});
            }

            if (API::Input().GetKeyTrigger(VK_L))
            {
                g_isDefaultCamera = !g_isDefaultCamera;
            }
        }

        /// <summary>
        /// 編集中のプロフィールを走行中の車へ反映する
        /// </summary>
        void FreeRunScene::ApplySuspensionSettings()
        {
            m_tuningProfile = Data::SuspensionSettingsIO::Sanitize(m_tuningProfile);
            if (m_pSuspension)
            {
                m_pSuspension->ApplyTuningProfile(m_tuningProfile);
            }
        }

        /// <summary>
        /// JSONから調整値を読み込み、車へ反映する
        /// </summary>
        void FreeRunScene::LoadSuspensionSettings()
        {
            const Data::SuspensionSettingsLoadResult result = Data::SuspensionSettingsIO::Load();
            m_tuningProfile                                 = result.profile;
            m_hasUnsavedChanges                             = !result.succeeded;
            m_tuningStatus                                  = result.message;
            ApplySuspensionSettings();
        }

        /// <summary>
        /// 編集中の調整値をJSONへ保存する
        /// </summary>
        bool FreeRunScene::SaveSuspensionSettings()
        {
            // Suspension Debug側で変更した値も保存対象へ取り込む。
            if (m_pSuspension)
            {
                m_tuningProfile = m_pSuspension->tuningProfile();
            }
            ApplySuspensionSettings();

            std::string errorMessage;
            if (!Data::SuspensionSettingsIO::Save(m_tuningProfile,
                                                  Data::SuspensionSettingsIO::DEFAULT_FILE_PATH,
                                                  &errorMessage))
            {
                m_tuningStatus = errorMessage;
                return false;
            }

            m_hasUnsavedChanges = false;
            m_tuningStatus      = "Settings saved.";
            return true;
        }

        /// <summary>
        /// フリー走行専用のサスペンション調整・保存UIを描画する
        /// </summary>
        void FreeRunScene::DrawSuspensionTuningUI()
        {
            ImGui::SetNextWindowSize(ImVec2(500.0f, 680.0f), ImGuiCond_FirstUseEver);
            if (!ImGui::Begin(m_tuningUIName.c_str()))
            {
                ImGui::End();
                return;
            }

            ImGui::Text("File: %s", Data::SuspensionSettingsIO::DEFAULT_FILE_PATH.data());
            if (m_hasUnsavedChanges)
            {
                ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.2f, 1.0f), "Status: Unsaved changes");
            }
            else
            {
                ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "Status: Saved");
            }
            if (!m_tuningStatus.empty())
            {
                ImGui::TextWrapped("%s", m_tuningStatus.c_str());
            }
            ImGui::TextDisabled("Slider changes are applied to the car immediately.");

            bool changed        = false;
            const auto drawAxle = [&changed](const char* label, Data::SuspensionAxleTuning& tuning)
            {
                if (!ImGui::CollapsingHeader(label, ImGuiTreeNodeFlags_DefaultOpen))
                {
                    return;
                }

                ImGui::PushID(label);
                changed |= ImGui::SliderFloat("Spring Stiffness", &tuning.springStiffness, 100.0f, 5000.0f, "%.0f N/m");
                changed |=
                    ImGui::SliderFloat("Compression Damping", &tuning.compressionDamping, 0.0f, 1000.0f, "%.0f Ns/m");
                changed |= ImGui::SliderFloat("Rebound Damping", &tuning.reboundDamping, 0.0f, 1500.0f, "%.0f Ns/m");
                changed |= ImGui::SliderFloat("Bump Start Ratio", &tuning.bumpStopStartRatio, 0.5f, 0.95f, "%.2f");
                changed |= ImGui::SliderFloat("Bump Stop Force", &tuning.bumpStopMaxForce, 0.0f, 10000.0f, "%.0f N");
                changed |= ImGui::SliderFloat("Wheel Max Force", &tuning.maxForce, 100.0f, 20000.0f, "%.0f N");
                ImGui::PopID();
            };

            drawAxle("Front Suspension", m_tuningProfile.front);
            drawAxle("Rear Suspension", m_tuningProfile.rear);

            if (ImGui::CollapsingHeader("Anti-Roll", ImGuiTreeNodeFlags_DefaultOpen))
            {
                changed |= ImGui::SliderFloat("Front Stiffness",
                                              &m_tuningProfile.antiRoll.frontStiffness,
                                              0.0f,
                                              2000.0f,
                                              "%.0f N/m");
                changed |= ImGui::SliderFloat("Rear Stiffness",
                                              &m_tuningProfile.antiRoll.rearStiffness,
                                              0.0f,
                                              2000.0f,
                                              "%.0f N/m");
                changed |= ImGui::SliderFloat("Anti-Roll Max Force",
                                              &m_tuningProfile.antiRoll.maxForce,
                                              0.0f,
                                              5000.0f,
                                              "%.0f N");
            }

            if (changed)
            {
                ApplySuspensionSettings();
                m_hasUnsavedChanges = true;
                m_tuningStatus      = "Settings applied to the current car.";
            }

            ImGui::Separator();
            if (ImGui::Button("Save Settings"))
            {
                (void)SaveSuspensionSettings();
            }
            ImGui::SameLine();
            if (ImGui::Button("Reload Saved"))
            {
                LoadSuspensionSettings();
            }
            ImGui::SameLine();
            if (ImGui::Button("Restore Defaults"))
            {
                m_tuningProfile     = Data::SuspensionSettingsIO::DefaultProfile();
                m_hasUnsavedChanges = true;
                m_tuningStatus      = "Defaults applied. Save to keep them.";
                ApplySuspensionSettings();
            }

            if (ImGui::Button("Save and Start Time Attack"))
            {
                if (SaveSuspensionSettings())
                {
                    m_startTimeAttack = true;
                }
            }

            ImGui::End();
        }
        /// <summary>
        /// ゲームシーンの描画処理
        /// </summary>
        void FreeRunScene::Draw()
        {
            // コンテナからゲームオブジェクトを取得
            const ObjectArrays& objects = m_container.layerArrays();

            if (g_isDefaultCamera)
            {
                // デフォルトカメラを使う場合は、カメラをセット
                m_cameras["default"]->Adapt();
            }
            else
            {
                // デフォルトカメラを使わない場合は、MainCameraをセット
                m_cameras["car"]->Adapt();
            }
            // 通常オブジェクトの描画
            for (size_t i = 0; i < GameObjectContainer::LAYER_COUNT; ++i)
            {
                if (i == static_cast<size_t>(Core::Layer::UI))
                {
                    continue;  // UIはスキップ
                }

                for (const auto& obj : objects[i])
                {
                    if (obj)
                    {
                        my::observer_ptr renderer = obj->FindComponent<Component::Renderer>();

                        // 描画コンポーネントを持っていてアクティブなものだけ描画する
                        if (renderer && renderer->IsActive())
                        {
                            // 描画範囲との当たり判定
                            if (!m_cameras["car"]->Intersects(renderer->bounds()))
                            {
                                continue;  // 描画範囲外なら描画をスキップ
                            }

                            renderer->Draw();
                        }
                    }
                }
            }

            // カメラをセット
            m_cameras["ui"]->Adapt();

            // UIオブジェクトの描画
            for (const auto& obj : objects[static_cast<size_t>(Core::Layer::UI)])
            {
                if (obj)
                {
                    my::observer_ptr renderer = obj->FindComponent<Component::Renderer>();

                    // 描画コンポーネントを持っていてアクティブなものだけ描画する
                    if (renderer && renderer->IsActive())
                    {
                        // 描画範囲との当たり判定
                        if (!m_cameras["ui"]->Intersects(renderer->bounds()))
                        {
                            continue;  // 描画範囲外の外なら描画をスキップ
                        }

                        renderer->Draw();
                    }
                }
            }
        }
    }  // namespace Scene
}  // namespace Game
