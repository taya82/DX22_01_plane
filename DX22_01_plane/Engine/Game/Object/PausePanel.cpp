//インクルード=================================================
#include "PausePanel.h"

#include <array>
#include <utility>

#include "Engine/Game/Data/FreeRunPanelStyle.h"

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
        /// <summary>
        /// ポーズメニューの描画名とフォントを準備する
        /// </summary>
        void PausePanel::OnAwake()
        {
            GameObject::OnAwake();
            m_panelName = "##PausePanel" + std::to_string(GetId());
            FreeRunPanelStyle::RegisterFont();
        }

        /// <summary>
        /// ポーズ開始時にキャンセルを選択し、描画を登録する
        /// </summary>
        void PausePanel::OnEnable()
        {
            m_selectedIndex = 0;
            m_action        = Action::None;
            System::UI::RegisterPanel(m_panelName,
                                      [this]()
                                      {
                                          DrawImGui();
                                      });
        }

        /// <summary>
        /// ポーズ終了時に描画を解除する
        /// </summary>
        void PausePanel::OnDisable()
        {
            System::UI::UnregisterPanel(m_panelName);
        }

        /// <summary>
        /// 描画中に決定した操作をシーンの更新時に一度だけ渡す
        /// </summary>
        /// <returns>決定された操作</returns>
        PausePanel::Action PausePanel::ConsumeAction()
        {
            return std::exchange(m_action, Action::None);
        }

        /// <summary>
        /// ゲーム画面を暗くし、中央のメニューで再開または遷移先を選ぶ
        /// </summary>
        void PausePanel::DrawImGui()
        {
            if (!IsActive() || !IsExistence() || API::Scene().GetTransitionLoadHandle().pStatus)
            {
                return;
            }

            struct Item
            {
                const char* label;
                Action action;
            };
            constexpr std::array<Item, 3> items {{
                {"閉じる", Action::Close},
                {"リトライ", Action::Retry},
                {"タイトルに戻る", Action::Title},
            }};
            constexpr int count = static_cast<int>(items.size());

            auto& input     = API::Input();
            const bool up   = input.IsKeyTrigger(VK_UP, InputContext::UI) || input.IsButtonTrigger(XINPUT_UP, InputContext::UI)
                              || input.IsLeftAnalogStickTrigger(StickDirection::UP, InputContext::UI);
            const bool down = input.IsKeyTrigger(VK_DOWN, InputContext::UI) || input.IsButtonTrigger(XINPUT_DOWN, InputContext::UI)
                              || input.IsLeftAnalogStickTrigger(StickDirection::DOWN, InputContext::UI);
            if (up != down)
            {
                m_selectedIndex = (m_selectedIndex + (down ? 1 : -1) + count) % count;
                API::Audio().Play("UiMoveSE");
            }

            const auto* viewport = ImGui::GetMainViewport();
            const float uiScale  = FreeRunPanelStyle::CalculateScale(*viewport);
            FreeRunPanelStyle::PushStyle(uiScale);
            ImGui::SetNextWindowViewport(viewport->ID);
            ImGui::SetNextWindowPos(viewport->Pos);
            ImGui::SetNextWindowSize(viewport->Size);
            ImGui::PushStyleColor(ImGuiCol_WindowBg, ImGui::GetStyleColorVec4(ImGuiCol_ModalWindowDimBg));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
            constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings
                                               | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoNav;
            const bool visible               = ImGui::Begin(m_panelName.c_str(), nullptr, flags);
            ImGui::PopStyleVar(2);
            ImGui::PopStyleColor();
            if (visible)
            {
                const ImVec2 size(320.0f * uiScale, 238.0f * uiScale);
                ImGui::SetCursorPos(ImVec2((viewport->Size.x - size.x) * 0.5f, (viewport->Size.y - size.y) * 0.5f));
                if (ImGui::BeginChild("##Menu", size, ImGuiChildFlags_Borders, flags))
                {
                    ImGui::SetWindowFontScale(uiScale);
                    ImGui::TextColored(ImVec4(1.00f, 0.59f, 0.25f, 1.00f), "ポーズ");
                    ImGui::Separator();
                    for (int i = 0; i < count; ++i)
                    {
                        if (i == m_selectedIndex)
                        {
                            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.94f, 0.49f, 0.12f, 1.00f));
                        }
                        if (ImGui::Button(items[i].label, ImVec2(-1.0f, 44.0f * uiScale)))
                        {
                            m_action = items[i].action;
                        }
                        if (i == m_selectedIndex)
                        {
                            ImGui::PopStyleColor();
                        }
                    }
                }
                ImGui::EndChild();
            }
            ImGui::End();
            FreeRunPanelStyle::PopStyle();

            if (input.IsButtonTrigger(XINPUT_B, InputContext::UI) || input.IsKeyTrigger(VK_BACK, InputContext::UI)
                || input.IsButtonTrigger(XINPUT_START, InputContext::UI) || input.IsKeyTrigger(VK_M, InputContext::UI))
            {
                m_action = Action::Close;
            }
            else if (input.IsButtonTrigger(XINPUT_A, InputContext::UI) || input.IsKeyTrigger(VK_RETURN, InputContext::UI))
            {
                m_action = items[m_selectedIndex].action;
            }
        }
    }  // namespace Object
}  // namespace Game
