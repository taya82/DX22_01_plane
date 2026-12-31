//インクルード=================================================
#include "ResultUI.h"

#include <cmath>
#include <format>
#include <string_view>
#include <utility>

#include "Engine/Game/Data/TimeAttackCanvas.h"
#include "Engine/Graphics/Assets/Texture.h"

// API
#include "Engine/API/TimerAPI.h"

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
        /// 自己ベスト更新時に画像を設定し、リザルトの表示開始から点滅させる
        /// </summary>
        /// <param name="texture">自己ベスト更新を知らせる画像</param>
        void ResultUI::SetNewRecordTexture(std::shared_ptr<const Graphics::Assets::Texture> texture)
        {
            m_newRecordTexture   = std::move(texture);
            m_newRecordStartTime = API::Timer().GetTotalTime();
        }

        /// <summary>
        /// リザルトの描画登録名を設定する
        /// </summary>
        void ResultUI::OnAwake()
        {
            GameObject::OnAwake();
            m_panelName = "ResultUI##" + std::to_string(GetId());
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
        /// 最初の3秒間は0.25秒ごとに表示と非表示を切り替え、その後は表示を続ける
        /// </summary>
        bool ResultUI::IsNewRecordVisible() const
        {
            if (!m_newRecordTexture)
            {
                return false;
            }

            constexpr double BLINK_DURATION = 3.0;
            constexpr double BLINK_PERIOD   = 0.5;
            const double elapsed            = API::Timer().GetTotalTime() - m_newRecordStartTime;
            return elapsed >= BLINK_DURATION || std::fmod(elapsed, BLINK_PERIOD) < BLINK_PERIOD * 0.5;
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
            if (IsNewRecordVisible())
            {
                // FINISH TIMEと同じ行に、画像の縦横比を保って区切り線の右端に揃える。
                if (const auto view = m_newRecordTexture->GetShaderResourceView())
                {
                    constexpr float WIDTH = 192.0f;
                    const float height    = WIDTH * m_newRecordTexture->GetHeight() / m_newRecordTexture->GetWidth();
                    const float top       = bottom - 155.0f - height * 0.5f;
                    ui.draw->AddImage(reinterpret_cast<ImTextureID>(view.get()), ui.Point(414 - WIDTH, top), ui.Point(414, top + height));
                }
            }
            ui.DrawTime(ui.Point(56, bottom - 150), 90, WHITE, m_resultTime);
            ui.DrawSeparator(58, 414, bottom - 58);

            // Tekoの英大文字を全角コロンと同じ高さに拡大し、下端を揃える。
            constexpr float LABEL_SIZE = 43.0f;
            constexpr float COLON_SIZE = 30.0f;
            ImVec2 cursor              = ui.Point(58, bottom - 45);
            const float labelY         = cursor.y - 10.0f * ui.scale;
            const auto drawPart        = [&](std::string_view text, float size, float y)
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
