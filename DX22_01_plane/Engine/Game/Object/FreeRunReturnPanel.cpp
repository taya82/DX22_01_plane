//インクルード=================================================
#include "FreeRunReturnPanel.h"

#include "Engine/Game/Component/CarAudio.h"
#include "Engine/Game/Data/FreeRunPanelStyle.h"
#include "Engine/Game/Data/SuspensionSettingsIO.h"
#include "Engine/Game/Scene/SceneTypes.h"

// API
#include "Engine/API/AudioManagerAPI.h"
#include "Engine/API/InputManagerAPI.h"
#include "Engine/API/SceneManagerAPI.h"

using System::Input::InputContext;
using System::Input::StickDirection;

namespace Game
{
    namespace Object
    {
        namespace
        {
            constexpr const char* RETURN_POPUP = "ステージ選択に戻る##FreeRunReturn";
            constexpr float BGM_FADE_SECONDS   = 1.0f;
        }  // namespace

        /// <summary>
        /// 復帰確認パネルの描画登録名を設定する
        /// </summary>
        void FreeRunReturnPanel::OnAwake()
        {
            GameObject::OnAwake();
            m_panelName = "##FreeRunReturnPanel" + std::to_string(GetId());
        }

        /// <summary>
        /// 戻るボタンと確認ダイアログの描画を登録する
        /// </summary>
        void FreeRunReturnPanel::OnEnable()
        {
            System::UI::RegisterPanel(m_panelName,
                                      [this]()
                                      {
                                          DrawImGui();
                                      });
        }

        /// <summary>
        /// 確認中の入力制限と描画登録を解除する
        /// </summary>
        void FreeRunReturnPanel::OnDisable()
        {
            ReleaseGameplayInput();
            System::UI::UnregisterPanel(m_panelName);
        }

        /// <summary>
        /// 画面左上のボタンまたは専用キーから、使用するプリセットの確認を開く
        /// </summary>
        void FreeRunReturnPanel::DrawImGui()
        {
            if (!IsActive() || !IsExistence() || API::Scene().GetTransitionLoadHandle().pStatus)
            {
                return;
            }

            // ステージ選択のロードに失敗してフリーランに戻った場合だけ再開する。
            if (m_fading)
            {
                API::Audio().Play("FreeRunBGM");
                API::Audio().Play("DesertWindSE");
                if (m_pCarAudio)
                {
                    m_pCarAudio->StartDrivingSounds();
                }
                m_fading = false;
            }

            const auto* viewport = ImGui::GetMainViewport();
            const float uiScale  = FreeRunPanelStyle::CalculateScale(*viewport);
            const float margin   = 16.0f * uiScale;
            FreeRunPanelStyle::PushStyle(uiScale);
            ImGui::SetNextWindowViewport(viewport->ID);
            ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + margin, viewport->WorkPos.y + margin), ImGuiCond_Always);

            constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings
                                               | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoFocusOnAppearing;
            if (ImGui::Begin(m_panelName.c_str(), nullptr, flags))
            {
                ImGui::SetWindowFontScale(uiScale);
                const bool pressed = ImGui::Button("ステージ選択に戻る：MENU");
                const bool shortcut =
                    API::Input().IsKeyTrigger(VK_M, InputContext::UI) || API::Input().IsButtonTrigger(XINPUT_START, InputContext::UI);
                if ((pressed || shortcut) && !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel))
                {
                    // タイムアタックと同じ保存データを参照し、調整中のスロットと区別する。
                    const auto settings    = Data::SuspensionSettingsIO::Load();
                    m_presetName           = settings.collection.presets[settings.collection.activePresetIndex].name;
                    m_blockedGameplayInput = !API::Input().IsGameplayInputBlocked();
                    m_cancelFocused        = false;
                    API::Input().SetGameplayInputBlocked(true);
                    ImGui::OpenPopup(RETURN_POPUP);
                    API::Audio().Play("UiOpenSE");
                }
                DrawConfirmation(uiScale);
            }
            ImGui::End();
            FreeRunPanelStyle::PopStyle();
        }

        /// <summary>
        /// タイムアタック用の保存済みプリセットを表示し、決定した場合にシーン遷移を始める
        /// </summary>
        /// <param name="uiScale">UIのスケール</param>
        void FreeRunReturnPanel::DrawConfirmation(float uiScale)
        {
            FreeRunPanelStyle::SetNextPopupCentered();
            constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings;
            if (!ImGui::BeginPopupModal(RETURN_POPUP, nullptr, flags))
            {
                return;
            }

            ImGui::SetWindowFontScale(uiScale);
            ImGui::TextDisabled("タイムアタックで使用するプリセット");
            ImGui::TextUnformatted(m_presetName.c_str());
            ImGui::Separator();
            ImGui::TextUnformatted("ステージ選択に戻りますか？");

            // ボタンの並びに合わせ、左スティックを倒した側へフォーカスを移す。
            const bool left  = API::Input().IsLeftAnalogStickTrigger(StickDirection::LEFT, InputContext::UI);
            const bool right = API::Input().IsLeftAnalogStickTrigger(StickDirection::RIGHT, InputContext::UI);
            if (left || right)
            {
                ImGui::SetKeyboardFocusHere(right ? 1 : 0);
                ImGui::SetNavCursorVisible(true);
            }

            const ImVec2 buttonSize(120.0f * uiScale, 0.0f);
            const bool confirmed = ImGui::Button("OK", buttonSize);
            ImGui::SetItemDefaultFocus();
            ImGui::SameLine();
            const bool cancelled     = ImGui::Button("キャンセル", buttonSize) || API::Input().IsButtonRelease(XINPUT_B, InputContext::UI)
                                       || API::Input().IsKeyTrigger(VK_BACK, InputContext::UI);
            const bool cancelFocused = ImGui::IsItemFocused();
            if (confirmed || cancelled)
            {
                API::Audio().Play(confirmed ? "UiConfirmSE" : "UiBackSE");
                ImGui::CloseCurrentPopup();
                ReleaseGameplayInput();
                if (confirmed)
                {
                    const auto load = API::Scene().LoadScene(Scene::STAGE_SELECT_SCENE, {Scene::LOAD_SCENE});
                    if (load.Get() != System::Scene::SceneLoadStatus::Failed)
                    {
                        API::Audio().FadeOut("FreeRunBGM", BGM_FADE_SECONDS);
                        API::Audio().FadeOut("DesertWindSE", BGM_FADE_SECONDS);
                        if (m_pCarAudio)
                        {
                            m_pCarAudio->FadeOutDrivingSounds(BGM_FADE_SECONDS);
                        }
                        m_fading = true;
                    }
                }
            }
            else if (m_cancelFocused != cancelFocused)
            {
                m_cancelFocused = cancelFocused;
                API::Audio().Play("UiMoveSE");
            }
            ImGui::EndPopup();
        }

        /// <summary>
        /// この確認画面が止めたゲーム入力だけを元に戻す
        /// </summary>
        void FreeRunReturnPanel::ReleaseGameplayInput()
        {
            if (m_blockedGameplayInput)
            {
                API::Input().SetGameplayInputBlocked(false);
                m_blockedGameplayInput = false;
            }
        }
    }  // namespace Object
}  // namespace Game
