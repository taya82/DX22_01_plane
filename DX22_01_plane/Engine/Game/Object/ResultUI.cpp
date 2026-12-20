//インクルード=================================================
#include "ResultUI.h"

#include <format>
#include <string_view>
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
        /// 車が見えるよう、確定タイムとリトライ・ネクストの操作案内を画面左下にまとめる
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
            ui.Text(ui.Point(58, bottom - 212), 32, HEADING, std::format("{}   /   RESULT", m_stageLabel));
            ui.DrawSeparator(58, 414, bottom - 177);
            ui.Text(ui.Point(58, bottom - 171), 30, MUTED, "FINISH TIME");
            ui.DrawTime(ui.Point(56, bottom - 150), 90, WHITE, m_resultTime);
            ui.DrawSeparator(58, 414, bottom - 58);

            // Tekoの英大文字を全角コロンと同じ高さに拡大し、下端を揃える。
            constexpr float LABEL_SIZE = 43.0f;
            constexpr float COLON_SIZE = 30.0f;
            ImVec2 cursor       = ui.Point(58, bottom - 45);
            const float labelY  = cursor.y - 10.0f * ui.scale;
            const auto drawPart = [&](std::string_view text, float size, float y)
            {
                ui.Text({cursor.x, y}, size, MUTED, text);
                cursor.x += ui.TextWidth(size, text);
            };
            drawPart("Y", LABEL_SIZE, labelY);
            drawPart("：", COLON_SIZE, cursor.y);
            drawPart("RETRY   A", LABEL_SIZE, labelY);
            drawPart("：", COLON_SIZE, cursor.y);
            drawPart("NEXT", LABEL_SIZE, labelY);
        }
    }  // namespace Object
}  // namespace Game
