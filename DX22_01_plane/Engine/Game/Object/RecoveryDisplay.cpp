//インクルード=================================================
#include "RecoveryDisplay.h"

#include <cmath>
#include <format>

#include "Engine/Game/Component/CarRecovery.h"
#include "Engine/Game/Data/FreeRunPanelStyle.h"
#include "Engine/Game/Data/TimeAttackCanvas.h"
#include "Engine/Game/Scene/SceneTypes.h"
#include "Engine/System/Scene/Scene.h"

// API
#include "Engine/API/InputManagerAPI.h"
#include "Engine/API/SceneManagerAPI.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// 復帰案内の描画登録名を設定する
        /// </summary>
        void RecoveryDisplay::OnAwake()
        {
            GameObject::OnAwake();
            m_panelName = "##RecoveryDisplay" + std::to_string(GetId());
        }

        /// <summary>
        /// 走行中の復帰案内を登録する
        /// </summary>
        void RecoveryDisplay::OnEnable()
        {
            System::UI::RegisterPanel(m_panelName,
                                      [this]()
                                      {
                                          DrawImGui();
                                      });
        }

        /// <summary>
        /// 復帰案内の描画登録を解除する
        /// </summary>
        void RecoveryDisplay::OnDisable()
        {
            System::UI::UnregisterPanel(m_panelName);
        }

        /// <summary>
        /// 横転が続いたとき、またはプレイヤーが復帰操作を始めたときに画面下部に案内を出す
        /// </summary>
        void RecoveryDisplay::DrawImGui() const
        {
            using namespace TimeAttackCanvas;
            if (!IsActive() || !IsExistence() || !m_recovery || !m_recovery->IsActiveInHierarchy())
            {
                return;
            }

            const float progress = m_recovery->GetHoldProgress();
            const float seconds  = m_recovery->GetAutoRecoverySeconds();
            if (progress <= 0.0f && seconds <= 0.0f)
            {
                return;
            }
            auto& scenes = API::Scene();
            if (API::Input().IsGameplayInputBlocked() || scenes.GetTransitionLoadHandle().pStatus
                || scenes.FindScene<System::Scene::Scene>(Scene::PAUSE_SCENE))
            {
                return;
            }

            // 秒数や操作キーの高さを日本語に揃えるため、英数字を拡大したパネル用フォントを使う。
            auto* viewport = ImGui::GetMainViewport();
            const Canvas ui {.view   = viewport,
                             .origin = viewport->GetCenter(),
                             .draw   = ImGui::GetBackgroundDrawList(viewport),
                             .font   = System::UI::GetFont(FreeRunPanelStyle::FONT_NAME)};
            if (ui.scale <= 0.0f)
            {
                return;
            }

            ui.DrawCard(-180, seconds > 0.0f ? 182.0f : 218.0f, 180, 296);
            if (seconds > 0.0f)
            {
                ui.Text(ui.Point(0, 195), 24, ACCENT, std::format("自動復帰まで {} 秒", static_cast<int>(std::ceil(seconds))), true);
            }
            ui.Text(ui.Point(0, 231), 22, WHITE, "Oキー / Xボタン 長押しで復帰", true);
            ui.draw->AddRectFilled(ui.Point(-154, 270), ui.Point(154, 278), SEPARATOR, 4.0f * ui.scale);
            if (progress > 0.0f)
            {
                ui.draw->AddRectFilled(ui.Point(-154, 270), ui.Point(-154 + 308 * progress, 278), ACCENT, 4.0f * ui.scale);
            }
        }
    }  // namespace Object
}  // namespace Game
