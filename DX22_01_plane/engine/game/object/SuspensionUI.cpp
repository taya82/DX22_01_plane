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
        /// 保存済みプリセットを車へ適用し、Release共通のImGuiLayerへパネルを登録する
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
        /// 編集中のプロフィールを走行中の車へ即時反映する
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
        /// JSONから全プリセットを読み込み、アクティブな設定を車へ反映する
        /// </summary>
        void SuspensionUI::LoadSettings()
        {
            const Data::SuspensionSettingsLoadResult result = Data::SuspensionSettingsIO::Load();
            m_presets                    = result.collection;
            m_selectedPresetIndex        = m_presets.activePresetIndex;
            m_tuningProfile              = m_presets.presets[m_selectedPresetIndex].profile;
            m_hasUnsavedChanges          = !result.succeeded || result.migratedLegacyFormat;
            m_statusMessage              = result.message;
            ApplySettings();
        }

        /// <summary>
        /// UIで選択した保存済みプリセットを車へ適用し、アクティブ番号を保存する
        /// </summary>
        bool SuspensionUI::LoadSelectedPreset()
        {
            Data::SuspensionPresetSlot& slot = m_presets.presets[m_selectedPresetIndex];
            if (!slot.used)
            {
                m_statusMessage = "The selected preset is empty.";
                return false;
            }

            m_tuningProfile              = slot.profile;
            m_presets.activePresetIndex  = m_selectedPresetIndex;
            m_hasUnsavedChanges          = false;
            ApplySettings();

            // GameSceneが同じプリセットを選べるよう、読込時にもアクティブ番号を記録する。
            std::string errorMessage;
            if (!Data::SuspensionSettingsIO::Save(
                    m_presets,
                    Data::SuspensionSettingsIO::DEFAULT_FILE_PATH,
                    &errorMessage))
            {
                m_statusMessage = "Preset was applied, but the active slot could not be saved: " + errorMessage;
                return false;
            }

            m_statusMessage = slot.name + " loaded and selected for Time Attack.";
            return true;
        }

        /// <summary>
        /// 現在車へ適用されている設定を、UIで選択したスロットへ保存する
        /// </summary>
        bool SuspensionUI::SaveSelectedPreset()
        {
            // 開発用テレメトリ等から値が変更された場合も、現在の車の値を保存対象にする。
            if (m_pSuspension)
            {
                m_tuningProfile = m_pSuspension->tuningProfile();
            }
            ApplySettings();

            Data::SuspensionPresetSlot& slot = m_presets.presets[m_selectedPresetIndex];
            slot.used                         = true;
            slot.profile                      = m_tuningProfile;
            m_presets.activePresetIndex       = m_selectedPresetIndex;
            m_presets                         = Data::SuspensionSettingsIO::Sanitize(m_presets);

            std::string errorMessage;
            if (!Data::SuspensionSettingsIO::Save(
                    m_presets,
                    Data::SuspensionSettingsIO::DEFAULT_FILE_PATH,
                    &errorMessage))
            {
                m_statusMessage = errorMessage;
                return false;
            }

            m_tuningProfile       = m_presets.presets[m_selectedPresetIndex].profile;
            m_hasUnsavedChanges   = false;
            m_statusMessage       = m_presets.presets[m_selectedPresetIndex].name +
                              " saved and selected for Time Attack.";
            return true;
        }

        /// <summary>
        /// サスペンション調整・プリセット保存用のImGuiウィンドウを描画する
        /// </summary>
        void SuspensionUI::DrawImGui()
        {
            if (!IsExistence() || !IsActive() || !m_pSuspension)
            {
                return;
            }

            ImGui::SetNextWindowSize(ImVec2(520.0f, 760.0f), ImGuiCond_FirstUseEver);
            if (!ImGui::Begin(m_uiFunctionName.c_str()))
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
            if (!m_statusMessage.empty())
            {
                ImGui::TextWrapped("%s", m_statusMessage.c_str());
            }

            ImGui::Separator();
            ImGui::Text("Preset Slots");
            for (std::size_t index = 0; index < m_presets.presets.size(); ++index)
            {
                const Data::SuspensionPresetSlot& slot = m_presets.presets[index];
                std::string label = slot.name;
                if (!slot.used)
                {
                    label += " (Empty)";
                }
                if (index == m_presets.activePresetIndex)
                {
                    label += " [Active]";
                }

                ImGui::PushID(static_cast<int>(index));
                if (ImGui::Selectable(label.c_str(), index == m_selectedPresetIndex))
                {
                    // スロット選択だけでは編集値を変えず、保存先または読込元だけを指定する。
                    m_selectedPresetIndex = index;
                }
                ImGui::PopID();
            }
            ImGui::TextDisabled("Selecting a slot does not load it. Use Load Selected Preset.");

            ImGui::Separator();
            ImGui::TextDisabled("Slider changes are applied to the car immediately.");

            bool changed = false;
            const auto drawAxle = [&changed](const char* label, Data::SuspensionAxleTuning& tuning)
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
                    "Front Stiffness", &m_tuningProfile.antiRoll.frontStiffness, 0.0f, 2000.0f, "%.0f N/m");
                changed |= ImGui::SliderFloat(
                    "Rear Stiffness", &m_tuningProfile.antiRoll.rearStiffness, 0.0f, 2000.0f, "%.0f N/m");
                changed |= ImGui::SliderFloat(
                    "Anti-Roll Max Force", &m_tuningProfile.antiRoll.maxForce, 0.0f, 5000.0f, "%.0f N");
            }

            if (changed)
            {
                ApplySettings();
                m_hasUnsavedChanges = true;
                m_statusMessage     = "Settings applied to the current car.";
            }

            ImGui::Separator();
            if (ImGui::Button("Save to Selected Preset"))
            {
                m_startAfterOverwrite = false;
                if (m_presets.presets[m_selectedPresetIndex].used)
                {
                    ImGui::OpenPopup("Overwrite Preset##SuspensionUI");
                }
                else
                {
                    (void)SaveSelectedPreset();
                }
            }

            ImGui::SameLine();
            ImGui::BeginDisabled(!m_presets.presets[m_selectedPresetIndex].used);
            if (ImGui::Button("Load Selected Preset"))
            {
                if (m_hasUnsavedChanges)
                {
                    ImGui::OpenPopup("Discard Changes##SuspensionUI");
                }
                else
                {
                    (void)LoadSelectedPreset();
                }
            }
            ImGui::EndDisabled();

            if (ImGui::Button("Restore Defaults"))
            {
                m_tuningProfile      = Data::SuspensionSettingsIO::DefaultProfile();
                m_hasUnsavedChanges = true;
                m_statusMessage     = "Defaults applied. Choose a slot and save to keep them.";
                ApplySettings();
            }

            if (ImGui::Button("Save and Start Time Attack"))
            {
                m_startAfterOverwrite = true;
                if (m_presets.presets[m_selectedPresetIndex].used)
                {
                    ImGui::OpenPopup("Overwrite Preset##SuspensionUI");
                }
                else if (SaveSelectedPreset())
                {
                    m_startTimeAttackRequest = true;
                    m_startAfterOverwrite    = false;
                }
            }

            if (ImGui::BeginPopupModal(
                    "Overwrite Preset##SuspensionUI", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::Text("Overwrite %s with the current settings?",
                            m_presets.presets[m_selectedPresetIndex].name.c_str());
                if (ImGui::Button("Overwrite", ImVec2(120.0f, 0.0f)))
                {
                    if (SaveSelectedPreset() && m_startAfterOverwrite)
                    {
                        m_startTimeAttackRequest = true;
                    }
                    m_startAfterOverwrite = false;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel", ImVec2(120.0f, 0.0f)))
                {
                    m_startAfterOverwrite = false;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }

            if (ImGui::BeginPopupModal(
                    "Discard Changes##SuspensionUI", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::Text("Discard the current unsaved changes and load %s?",
                            m_presets.presets[m_selectedPresetIndex].name.c_str());
                if (ImGui::Button("Discard and Load", ImVec2(140.0f, 0.0f)))
                {
                    (void)LoadSelectedPreset();
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel", ImVec2(120.0f, 0.0f)))
                {
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }

            ImGui::End();
        }

        bool SuspensionUI::ConsumeStartTimeAttackRequest()
        {
            return std::exchange(m_startTimeAttackRequest, false);
        }
    }  // namespace Object
}  // namespace Game
