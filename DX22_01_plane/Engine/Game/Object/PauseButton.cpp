//インクルード=================================================
#include "PauseButton.h"

#include "Engine/Game/Data/FreeRunPanelStyle.h"
#include "Engine/Game/Scene/SceneTypes.h"
#include "Engine/System/Scene/Scene.h"

// API
#include "Engine/API/InputManagerAPI.h"
#include "Engine/API/SceneManagerAPI.h"

using System::Input::InputContext;

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// ポーズボタンの描画名とフォントを準備する
        /// </summary>
        void PauseButton::OnAwake()
        {
            GameObject::OnAwake();
            m_panelName = "##PauseButton" + std::to_string(GetId());
            FreeRunPanelStyle::RegisterFont();
        }

        /// <summary>
        /// 走行開始時にポーズボタンの描画を登録する
        /// </summary>
        void PauseButton::OnEnable()
        {
            System::UI::RegisterPanel(m_panelName,
                                      [this]()
                                      {
                                          DrawImGui();
                                      });
        }

        /// <summary>
        /// ゴール時とシーン終了時に描画を解除する
        /// </summary>
        void PauseButton::OnDisable()
        {
            System::UI::UnregisterPanel(m_panelName);
        }

        /// <summary>
        /// 画面右上のボタンまたはMENU入力で走行を一時停止する
        /// </summary>
        void PauseButton::DrawImGui()
        {
            auto& scenes = API::Scene();
            if (!IsActive() || !IsExistence() || scenes.GetTransitionLoadHandle().pStatus || scenes.IsLoading()
                || scenes.FindScene<System::Scene::Scene>(Scene::PAUSE_SCENE))
            {
                return;
            }

            const auto* viewport = ImGui::GetMainViewport();
            const float uiScale  = FreeRunPanelStyle::CalculateScale(*viewport);
            const float margin   = FreeRunPanelStyle::HUD_MARGIN * uiScale;
            FreeRunPanelStyle::PushStyle(uiScale);
            ImGui::SetNextWindowViewport(viewport->ID);
            ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + viewport->WorkSize.x - margin, viewport->WorkPos.y + margin),
                                    ImGuiCond_Always,
                                    ImVec2(1.0f, 0.0f));

            constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings
                                               | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoFocusOnAppearing;
            if (ImGui::Begin(m_panelName.c_str(), nullptr, flags))
            {
                ImGui::SetWindowFontScale(uiScale);
                const bool pressed = ImGui::Button("ポーズ：MENU");
                const bool shortcut =
                    API::Input().IsKeyTrigger(VK_M, InputContext::UI) || API::Input().IsButtonTrigger(XINPUT_START, InputContext::UI);
                if ((pressed || shortcut) && !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel))
                {
                    scenes.AddScene(Scene::PAUSE_SCENE, System::Scene::SceneMode::Overlay);
                }
            }
            ImGui::End();
            FreeRunPanelStyle::PopStyle();
        }
    }  // namespace Object
}  // namespace Game
