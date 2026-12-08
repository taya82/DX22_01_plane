//インクルード=================================================
#include "ResultUI.h"

#include <format>
#include <utility>

#include "Engine/Game/Data/TimeAttackCanvas.h"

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
            ui.DrawCard(32, bottom - 228, 440, bottom);
            ui.Text(ui.Point(58, bottom - 209), 26, HEADING, std::format("{}   /   RESULT", m_stageLabel));
            ui.DrawSeparator(58, 414, bottom - 177);
            ui.Text(ui.Point(58, bottom - 169), 24, MUTED, "FINISH TIME");
            ui.DrawTime(ui.Point(56, bottom - 147), 76, WHITE, m_resultTime);
            ui.DrawSeparator(58, 414, bottom - 58);
            ui.Text(ui.Point(58, bottom - 42), 23, MUTED, "R / Y    RETRY       ENTER / A    TITLE");
        }
    }  // namespace Object
}  // namespace Game
