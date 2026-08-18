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
            m_uiFunctionName = "サスペンション調整##SuspensionTuning" + std::to_string(id());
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
                m_statusMessage = "選択したプリセットは空です。";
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
                m_statusMessage = "プリセットは適用しましたが、使用中スロットを保存できませんでした: " + errorMessage;
                return false;
            }

            m_statusMessage = slot.name + "を読み込み、タイムアタック用に選択しました。";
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
                              "へ保存し、タイムアタック用に選択しました。";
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

            ImGui::Text("保存ファイル: %s", Data::SuspensionSettingsIO::DEFAULT_FILE_PATH.data());
            if (m_hasUnsavedChanges)
            {
                ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.2f, 1.0f), "状態: 未保存の変更があります");
            }
            else
            {
                ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "状態: 保存済み");
            }
            if (!m_statusMessage.empty())
            {
                ImGui::TextWrapped("%s", m_statusMessage.c_str());
            }

            ImGui::Separator();
            ImGui::Text("プリセット");
            for (std::size_t index = 0; index < m_presets.presets.size(); ++index)
            {
                const Data::SuspensionPresetSlot& slot = m_presets.presets[index];
                std::string label = slot.name;
                if (!slot.used)
                {
                    label += "（空き）";
                }
                if (index == m_presets.activePresetIndex)
                {
                    label += "［使用中］";
                }

                ImGui::PushID(static_cast<int>(index));
                if (ImGui::Selectable(label.c_str(), index == m_selectedPresetIndex))
                {
                    // スロット選択だけでは編集値を変えず、保存先または読込元だけを指定する。
                    m_selectedPresetIndex = index;
                }
                ImGui::PopID();
            }
            ImGui::TextDisabled("選択しただけでは設定は変わりません。「選択したプリセットを読込」を押してください。");

            ImGui::Separator();
            ImGui::TextDisabled("スライダーの変更は、現在の車へすぐに反映されます。");

            bool changed = false;
            const auto drawAxle = [&changed](const char* label, Data::SuspensionAxleTuning& tuning)
            {
                if (!ImGui::CollapsingHeader(label, ImGuiTreeNodeFlags_DefaultOpen))
                {
                    return;
                }

                ImGui::PushID(label);
                changed |= ImGui::SliderFloat(
                    "ばね定数", &tuning.springStiffness, 100.0f, 5000.0f, "%.0f N/m");
                changed |= ImGui::SliderFloat(
                    "縮み側の減衰力", &tuning.compressionDamping, 0.0f, 1000.0f, "%.0f Ns/m");
                changed |= ImGui::SliderFloat(
                    "伸び側の減衰力", &tuning.reboundDamping, 0.0f, 1500.0f, "%.0f Ns/m");
                changed |= ImGui::SliderFloat(
                    "底突き防止の開始位置", &tuning.bumpStopStartRatio, 0.5f, 0.95f, "%.2f");
                changed |= ImGui::SliderFloat(
                    "底突き防止の最大力", &tuning.bumpStopMaxForce, 0.0f, 10000.0f, "%.0f N");
                changed |= ImGui::SliderFloat(
                    "1輪の最大支持力", &tuning.maxForce, 100.0f, 20000.0f, "%.0f N");
                ImGui::PopID();
            };

            drawAxle("フロントサスペンション", m_tuningProfile.front);
            drawAxle("リアサスペンション", m_tuningProfile.rear);

            if (ImGui::CollapsingHeader("アンチロールバー", ImGuiTreeNodeFlags_DefaultOpen))
            {
                changed |= ImGui::SliderFloat(
                    "フロント剛性", &m_tuningProfile.antiRoll.frontStiffness, 0.0f, 2000.0f, "%.0f N/m");
                changed |= ImGui::SliderFloat(
                    "リア剛性", &m_tuningProfile.antiRoll.rearStiffness, 0.0f, 2000.0f, "%.0f N/m");
                changed |= ImGui::SliderFloat(
                    "最大復元力", &m_tuningProfile.antiRoll.maxForce, 0.0f, 5000.0f, "%.0f N");
            }

            if (changed)
            {
                ApplySettings();
                m_hasUnsavedChanges = true;
                m_statusMessage     = "変更した設定を現在の車へ反映しました。";
            }

            ImGui::Separator();
            if (ImGui::Button("選択したプリセットへ保存"))
            {
                m_startAfterOverwrite = false;
                if (m_presets.presets[m_selectedPresetIndex].used)
                {
                    ImGui::OpenPopup("プリセットの上書き##SuspensionUI");
                }
                else
                {
                    (void)SaveSelectedPreset();
                }
            }

            ImGui::SameLine();
            ImGui::BeginDisabled(!m_presets.presets[m_selectedPresetIndex].used);
            if (ImGui::Button("選択したプリセットを読込"))
            {
                if (m_hasUnsavedChanges)
                {
                    ImGui::OpenPopup("未保存設定の破棄##SuspensionUI");
                }
                else
                {
                    (void)LoadSelectedPreset();
                }
            }
            ImGui::EndDisabled();

            if (ImGui::Button("初期設定へ戻す"))
            {
                m_tuningProfile      = Data::SuspensionSettingsIO::DefaultProfile();
                m_hasUnsavedChanges = true;
                m_statusMessage     = "初期設定を適用しました。残す場合はプリセットを選択して保存してください。";
                ApplySettings();
            }

            if (ImGui::Button("保存してタイムアタックを開始"))
            {
                m_startAfterOverwrite = true;
                if (m_presets.presets[m_selectedPresetIndex].used)
                {
                    ImGui::OpenPopup("プリセットの上書き##SuspensionUI");
                }
                else if (SaveSelectedPreset())
                {
                    m_startTimeAttackRequest = true;
                    m_startAfterOverwrite    = false;
                }
            }

            if (ImGui::BeginPopupModal(
                    "プリセットの上書き##SuspensionUI", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::Text("現在の設定で%sを上書きしますか？",
                            m_presets.presets[m_selectedPresetIndex].name.c_str());
                if (ImGui::Button("上書きする", ImVec2(120.0f, 0.0f)))
                {
                    if (SaveSelectedPreset() && m_startAfterOverwrite)
                    {
                        m_startTimeAttackRequest = true;
                    }
                    m_startAfterOverwrite = false;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("キャンセル", ImVec2(120.0f, 0.0f)))
                {
                    m_startAfterOverwrite = false;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }

            if (ImGui::BeginPopupModal(
                    "未保存設定の破棄##SuspensionUI", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::Text("未保存の変更を破棄して%sを読み込みますか？",
                            m_presets.presets[m_selectedPresetIndex].name.c_str());
                if (ImGui::Button("破棄して読み込む", ImVec2(140.0f, 0.0f)))
                {
                    (void)LoadSelectedPreset();
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("キャンセル", ImVec2(120.0f, 0.0f)))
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
