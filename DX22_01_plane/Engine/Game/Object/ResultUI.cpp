//インクルード=================================================
#include "ResultUI.h"

#include <format>
#include <utility>

#include "TimeAttackCanvas.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// リザルト用のステージ名と確定タイムを受け取る
        /// </summary>
        /// <param name="layer">レイヤー</param>
        /// <param name="scene">所属シーン</param>
        /// <param name="stageLabel">表示するステージ名</param>
        /// <param name="resultTime">ゴール通過時に確定したタイム [s]</param>
        ResultUI::ResultUI(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene, std::string stageLabel, double resultTime) :
            GameObject(layer, scene),
            m_stageLabel(std::move(stageLabel)),
            m_resultTime(resultTime)
        {}

        /// <summary>
        /// フォントを準備し、このオブジェクト専用の描画登録名を決める
        /// </summary>
        void ResultUI::OnAwake()
        {
            GameObject::OnAwake();
            m_panelName = "ResultUI##" + std::to_string(GetId());
            TimeAttackCanvas::RegisterFont();
        }

        /// <summary>
        /// 表示を有効にしたときにリザルトの描画を登録する
        /// </summary>
        void ResultUI::OnEnable()
        {
            System::UI::RegisterPanel(m_panelName,
                                      [this]()
                                      {
                                          if (IsActive() && IsExistence())
                                          {
                                              Draw();
                                          }
                                      });
        }

        /// <summary>
        /// 非表示またはシーン終了時にリザルトの描画を解除する
        /// </summary>
        void ResultUI::OnDisable()
        {
            System::UI::UnregisterPanel(m_panelName);
        }

        /// <summary>
        /// 車が見えるよう、確定タイムとリトライ・タイトルの操作案内を画面左下にまとめる
        /// </summary>
        void ResultUI::Draw() const
        {
            using namespace TimeAttackCanvas;
            const Canvas ui;
            if (ui.scale <= 0.0f)
            {
                return;
            }
            const float bottom = ui.view->Size.y / ui.scale - 32.0f;
            ui.draw->AddRectFilled(ui.Point(32, bottom - 228), ui.Point(440, bottom), INK, 6.0f * ui.scale);
            ui.draw->AddRectFilled(ui.Point(32, bottom - 228), ui.Point(440, bottom - 224), GOLD);
            ui.Text(ui.Point(58, bottom - 209), 26, GOLD, std::format("{}   /   RESULT", m_stageLabel));
            ui.Text(ui.Point(58, bottom - 169), 24, WHITE, "FINISH TIME");
            ui.Text(ui.Point(56, bottom - 147), 76, WHITE, FormatTime(m_resultTime));
            ui.draw->AddLine(ui.Point(58, bottom - 58), ui.Point(414, bottom - 58), IM_COL32(146, 156, 151, 160));
            ui.Text(ui.Point(58, bottom - 42), 23, WHITE, "R / Y    RETRY       ENTER / A    TITLE");
        }
    }  // namespace Object
}  // namespace Game
