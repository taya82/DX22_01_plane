//インクルード=================================================
#include "TimeAttackDisplay.h"

#include <cmath>
#include <format>
#include <string_view>
#include <utility>

#include "Engine/Game/Data/TimeAttackCanvas.h"
#include "Engine/System/UI/Renderer.h"
#include "StageManager.h"

// API
#include "Engine/API/SceneManagerAPI.h"

namespace Game
{
    namespace Object
    {
        namespace
        {
            using namespace TimeAttackCanvas;

            /// <summary>
            /// スタートとゴールの合図を画面中央の同じ位置に重ねる
            /// </summary>
            void DrawSignal(const Canvas& ui, std::string_view signal)
            {
                const ImVec2 center(ui.view->GetCenter().x, ui.view->Pos.y + ui.view->Size.y * 0.25f);
                ui.Text(center, 94, ACCENT, signal, true);
            }

            /// <summary>
            /// 残り秒数を表示し、操作解禁後は短時間だけGOに切り替える
            /// </summary>
            void DrawCountdown(float remaining)
            {
                const Canvas ui;
                if (ui.scale > 0.0f && remaining > -TimeAttackDisplay::GO_SECONDS)
                {
                    DrawSignal(ui, remaining > 0.0f ? std::to_string(static_cast<int>(std::ceil(remaining))) : "GO");
                }
            }

            /// <summary>
            /// 走行中のタイムと通過数を表示し、開始と終了の合図を画面中央に重ねる
            /// </summary>
            /// <param name="stage">ステージ名</param>
            /// <param name="race">レース情報</param>
            /// <param name="countdown">カウントダウン</param>
            void DrawRace(std::string_view stage, const StageManager& race, float countdown)
            {
                using State = StageManager::State;
                const Canvas ui;
                if (ui.scale <= 0.0f)
                {
                    return;
                }
                const auto state = race.GetState();
                if (state == State::Running)
                {
                    ui.DrawCard(28, 24, 264, 159);
                    ui.Text(ui.Point(48, 34), 23, HEADING, stage);
                    ui.DrawSeparator(48, 244, 62);
                    ui.DrawTime(ui.Point(48, 64), 48, WHITE, race.GetTime());
                    ui.Text(ui.Point(48, 122), 23, MUTED, "CHECKPOINT");
                    ui.Text(ui.Point(176, 122), 23, WHITE, std::format("{} / {}", race.GetPassedCount(), race.GetCheckPointCount()));
                }

                if (state == State::Finished)
                {
                    DrawSignal(ui, "FINISH");
                }
                else if (state == State::Ready || race.GetTime() < TimeAttackDisplay::GO_SECONDS)
                {
                    DrawCountdown(countdown);
                }
            }
        }  // namespace

        /// <summary>
        /// 走行HUDが参照するステージ名と進行管理を設定する
        /// </summary>
        /// <param name="layer">レイヤー</param>
        /// <param name="scene">所属シーン</param>
        /// <param name="stageLabel">表示するステージ名</param>
        /// <param name="race">同じシーンが所有する進行管理</param>
        TimeAttackDisplay::TimeAttackDisplay(Core::Layer layer,
                                             my::observer_ptr<Scene::GameScene> scene,
                                             std::string stageLabel,
                                             const StageManager& race) :
            GameObject(layer, scene),
            m_stageLabel(std::move(stageLabel)),
            m_race(&race)
        {}

        /// <summary>
        /// 走行HUDのフォントを準備し、オブジェクトIDでパネルを識別する
        /// </summary>
        void TimeAttackDisplay::OnAwake()
        {
            GameObject::OnAwake();
            m_panelName = "TimeAttackDisplay##" + std::to_string(GetId());
            TimeAttackCanvas::RegisterFont();
        }

        /// <summary>
        /// 表示を有効にしたときにImGuiの描画を登録する
        /// </summary>
        void TimeAttackDisplay::OnEnable()
        {
            System::UI::RegisterPanel(m_panelName,
                                      [this]()
                                      {
                                          Draw();
                                      });
        }

        /// <summary>
        /// 非表示にするときと、シーン終了でオブジェクトが破棄されるときに描画を解除する
        /// </summary>
        void TimeAttackDisplay::OnDisable()
        {
            System::UI::UnregisterPanel(m_panelName);
        }

        /// <summary>
        /// ロード画面が出ている間はHUDを隠し、生成時に渡された走行情報を描画する
        /// </summary>
        void TimeAttackDisplay::Draw() const
        {
            if (!IsActive() || !IsExistence() || API::Scene().GetTransitionLoadHandle().pStatus)
            {
                return;
            }
            if (m_race)
            {
                DrawRace(m_stageLabel, *m_race, m_countdown);
            }
            else
            {
                DrawCountdown(m_countdown);
            }
        }
    }  // namespace Object
}  // namespace Game
