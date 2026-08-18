//インクルード=================================================
#include "SuspensionUI.h"

#include <utility>

#include "engine/game/component/SuspensionComponent.h"
#include "engine/game/data/SuspensionSettingsIO.h"
#include "engine/system/ui/ImGuiLayer.h"
#include "engine/utility/imgui/imgui.h"

namespace Game
{
    namespace Object
    {
        SuspensionUI::SuspensionUI(
            Core::Layer layer,
            my::observer_ptr<Component::SuspensionComponent> suspension) :
            GameObject(layer),
            m_pSuspension(suspension)
        {}

        SuspensionUI::~SuspensionUI() = default;

        /// <summary>
        /// 保存設定を車へ適用し、Release共通のImGuiLayerへパネルを登録する
        /// </summary>
        void SuspensionUI::Initialize()
        {
            GameObject::Initialize();

            LoadSettings();

            // 複数インスタンスが存在しても登録名が衝突しないようBehaviourのIDを使用する。
            m_uiFunctionName = "Suspension Tuning##" + std::to_string(id());
            System::UI::ImGuiLayer::RegisterPanel(
                m_uiFunctionName,
                [this]()
                {
                    DrawImGui();
                });
        }

        /// <summary>
        /// ImGuiLayerからパネルを解除して、参照とコンポーネントを破棄する
        /// </summary>
        void SuspensionUI::Finalize()
        {
            if (!m_uiFunctionName.empty())
            {
                System::UI::ImGuiLayer::UnregisterPanel(m_uiFunctionName);
                m_uiFunctionName.clear();
            }

            m_pSuspension.reset();
            GameObject::Finalize();
        }

        /// <summary>
        /// 編集中のプロフィールを走行中の車へ反映する
        /// </summary>
        void SuspensionUI::ApplySettings()
        {
            m_tuningProfile = Data::SuspensionSettingsIO::Sanitize(m_tuningProfile);
            if (m_pSuspension)
            {
                m_pSuspension->ApplyTuningProfile(m_tuningProfile);
            }
        }

        /// <summary>
        /// JSONから設定を読み込み、走行中の車へ反映する
        /// </summary>
        void SuspensionUI::LoadSettings()
        {
            const Data::SuspensionSettingsLoadResult result =
                Data::SuspensionSettingsIO::Load();
            m_tuningProfile      = result.profile;
            m_hasUnsavedChanges = !result.succeeded;
            m_statusMessage     = result.message;
            ApplySettings();
        }

        /// <summary>
        /// 現在車へ適用されている設定をJSONへ保存する
        /// </summary>
        bool SuspensionUI::SaveSettings()
        {
            // 開発用Suspension Debugで変更された値も保存対象へ取り込む。
            if (m_pSuspension)
            {
                m_tuningProfile = m_pSuspension->tuningProfile();
            }
            ApplySettings();

            std::string errorMessage;
            if (!Data::SuspensionSettingsIO::Save(
                    m_tuningProfile,
                    Data::SuspensionSettingsIO::DEFAULT_FILE_PATH,
                    &errorMessage))
            {
                m_statusMessage = errorMessage;
                return false;
            }

            m_hasUnsavedChanges = false;
            m_statusMessage     = "Settings saved.";
            return true;
        }

        /// <summary>
        /// サスペンション調整・保存用のImGuiウィンドウを描画する
        /// </summary>
        void SuspensionUI::DrawImGui()
        {
            if (!IsExistence() || !IsActive() || !m_pSuspension)
            {
                return;
            }

            ImGui::SetNextWindowSize(ImVec2(500.0f, 680.0f), ImGuiCond_FirstUseEver);
            if (!ImGui::Begin(m_uiFunctionName.c_str()))
            {
                ImGui::End();
                return;
            }

            ImGui::Text("File: %s", Data::SuspensionSettingsIO::DEFAULT_FILE_PATH.data());
            if (m_hasUnsavedChanges)
            {
                ImGui::TextColored(
                    ImVec4(1.0f, 0.75f, 0.2f, 1.0f), "Status: Unsaved changes");
            }
            else
            {
                ImGui::TextColored(
                    ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "Status: Saved");
            }
            if (!m_statusMessage.empty())
            {
                ImGui::TextWrapped("%s", m_statusMessage.c_str());
            }
            ImGui::TextDisabled("Slider changes are applied to the car immediately.");

            bool changed = false;
            const auto drawAxle = [&changed](const char* label,
                                             Data::SuspensionAxleTuning& tuning)
            {
                if (!ImGui::CollapsingHeader(label, ImGuiTreeNodeFlags_DefaultOpen))
                {
                    return;
                }

                ImGui::PushID(label);
                changed |= ImGui::SliderFloat(
                    "Spring Stiffness", &tuning.springStiffness, 100.0f, 5000.0f, "%.0f N/m");
                changed |= ImGui::SliderFloat(
                    "Compression Damping", &tuning.compressionDamping, 0.0f, 1000.0f, "%.0f Ns/m");
                changed |= ImGui::SliderFloat(
                    "Rebound Damping", &tuning.reboundDamping, 0.0f, 1500.0f, "%.0f Ns/m");
                changed |= ImGui::SliderFloat(
                    "Bump Start Ratio", &tuning.bumpStopStartRatio, 0.5f, 0.95f, "%.2f");
                changed |= ImGui::SliderFloat(
                    "Bump Stop Force", &tuning.bumpStopMaxForce, 0.0f, 10000.0f, "%.0f N");
                changed |= ImGui::SliderFloat(
                    "Wheel Max Force", &tuning.maxForce, 100.0f, 20000.0f, "%.0f N");
                ImGui::PopID();
            };

            drawAxle("Front Suspension", m_tuningProfile.front);
            drawAxle("Rear Suspension", m_tuningProfile.rear);

            if (ImGui::CollapsingHeader("Anti-Roll", ImGuiTreeNodeFlags_DefaultOpen))
            {
                changed |= ImGui::SliderFloat(
                    "Front Stiffness",
                    &m_tuningProfile.antiRoll.frontStiffness,
                    0.0f,
                    2000.0f,
                    "%.0f N/m");
                changed |= ImGui::SliderFloat(
                    "Rear Stiffness",
                    &m_tuningProfile.antiRoll.rearStiffness,
                    0.0f,
                    2000.0f,
                    "%.0f N/m");
                changed |= ImGui::SliderFloat(
                    "Anti-Roll Max Force",
                    &m_tuningProfile.antiRoll.maxForce,
                    0.0f,
                    5000.0f,
                    "%.0f N");
            }

            if (changed)
            {
                ApplySettings();
                m_hasUnsavedChanges = true;
                m_statusMessage     = "Settings applied to the current car.";
            }

            ImGui::Separator();
            if (ImGui::Button("Save Settings"))
            {
                (void)SaveSettings();
            }
            ImGui::SameLine();
            if (ImGui::Button("Reload Saved"))
            {
                LoadSettings();
            }
            ImGui::SameLine();
            if (ImGui::Button("Restore Defaults"))
            {
                m_tuningProfile      = Data::SuspensionSettingsIO::DefaultProfile();
                m_hasUnsavedChanges = true;
                m_statusMessage     = "Defaults applied. Save to keep them.";
                ApplySettings();
            }

            if (ImGui::Button("Save and Start Time Attack") && SaveSettings())
            {
                m_startTimeAttackRequest = true;
            }

            ImGui::End();
        }

        bool SuspensionUI::ConsumeStartTimeAttackRequest()
        {
            return std::exchange(m_startTimeAttackRequest, false);
        }
    }  // namespace Object
}  // namespace Game
