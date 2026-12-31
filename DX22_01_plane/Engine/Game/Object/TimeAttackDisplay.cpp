//インクルード=================================================
#include "TimeAttackDisplay.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <stdexcept>
#include <utility>

#include "Engine/Game/Component/SpriteRenderer.h"
#include "Engine/Game/Component/Transform.h"
#include "Engine/Game/Data/FreeRunPanelStyle.h"
#include "Engine/Game/Data/TimeAttackCanvas.h"
#include "Engine/Graphics/Assets/Texture.h"
#include "Engine/System/UI/Renderer.h"
#include "Engine/System/Window/Window.h"
#include "StageManager.h"

// API
#include "Engine/API/AudioManagerAPI.h"
#include "Engine/API/SceneManagerAPI.h"

namespace Game
{
    namespace Object
    {
        namespace
        {
            constexpr float CHECKPOINT_FONT_SIZE = 28.0f;

            /// <summary>
            /// 通過数だけを中央から少し弾ませ、数字の上を金色の光が左から右へ横切る
            /// </summary>
            /// <param name="ui">走行HUDの描画先</param>
            /// <param name="race">通過数と演出の進行度を管理するステージ</param>
            void DrawCheckPointCount(const TimeAttackCanvas::Canvas& ui, const StageManager& race)
            {
                constexpr ImU32 GOLD = IM_COL32(255, 204, 104, 255);

                const ImVec2 origin  = ui.Point(148, 98);
                const float progress = race.GetLastPassEffectProgress();
                if (progress >= 1.0f)
                {
                    ui.Text(origin,
                            CHECKPOINT_FONT_SIZE,
                            TimeAttackCanvas::WHITE,
                            std::format("{} / {}", race.GetPassedCount(), race.GetCheckPointCount()));
                    return;
                }

                const std::string count = std::to_string(race.GetPassedCount());
                const float width       = ui.TextWidth(CHECKPOINT_FONT_SIZE, count);
                const float pulse       = 4.0f * progress * (1.0f - progress);
                const float size        = CHECKPOINT_FONT_SIZE + 5.0f * pulse;
                const float scaledWidth = ui.TextWidth(size, count);
                const ImVec2 pos        = {origin.x + (width - scaledWidth) * 0.5f, origin.y - (size - CHECKPOINT_FONT_SIZE) * ui.scale * 0.5f};

                ui.Text(pos, size, TimeAttackCanvas::WHITE, count);
                ui.Text({origin.x + width, origin.y}, CHECKPOINT_FONT_SIZE, TimeAttackCanvas::WHITE, std::format(" / {}", race.GetCheckPointCount()));

                const float band = scaledWidth * 0.45f;
                const float edge = pos.x + (scaledWidth + band) * progress;
                ui.draw->PushClipRect({edge - band, pos.y}, {edge, pos.y + size * ui.scale}, true);
                ui.Text(pos, size, GOLD, count);
                ui.draw->PopClipRect();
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
            UIObject(layer, scene),
            m_stageLabel(std::move(stageLabel)),
            m_race(&race)
        {}

        /// <summary>
        /// 合図のスプライトとタイムアタック用の走行HUDを準備する
        /// </summary>
        void TimeAttackDisplay::OnAwake()
        {
            UIObject::OnAwake();
            m_signalRenderer = FindSpriteRenderer(DEFAULT_SPRITE);
            if (!m_signalRenderer)
            {
                throw std::runtime_error("Failed to initialize race signal sprite");
            }
            m_signalRenderer->Deactivation();
            if (m_race)
            {
                m_panelName = "TimeAttackDisplay##" + std::to_string(GetId());
            }
        }

        /// <summary>
        /// 画面上部に現在の合図を表示する。数字のコマは左から3、2、1の順。
        /// </summary>
        void TimeAttackDisplay::LateUpdate()
        {
            UIObject::LateUpdate();
            std::shared_ptr<const Graphics::Assets::Texture> texture;
            if (!API::Scene().GetTransitionLoadHandle().pStatus)
            {
                if (m_race && m_race->GetState() == StageManager::State::Finished)
                {
                    texture = m_finishTexture;
                }
                else if (m_countdown > 0.0f)
                {
                    texture = m_countdownTexture;
                }
                else if (m_countdown > -GO_SECONDS && (!m_race || m_race->GetTime() < GO_SECONDS))
                {
                    texture = m_goTexture;
                }
            }
            if (!texture)
            {
                m_signalRenderer->Deactivation();
                return;
            }

            // ロード画面が外れてから、数字とGOの切り替わりに一度だけ鳴らす。
            const int digit = texture == m_countdownTexture ? std::clamp(static_cast<int>(std::ceil(m_countdown)), 1, 3) : 0;
            if (texture != m_finishTexture && digit != m_lastCountdownDigit)
            {
                API::Audio().Play(digit == 0 ? "GoSE" : "CountdownSE");
                m_lastCountdownDigit = digit;
            }

            const float textureWidth = static_cast<float>(texture->GetWidth());
            float sourceWidth        = textureWidth;
            float sourceX            = 0.0f;
            float phase              = 0.0f;
            if (texture == m_countdownTexture)
            {
                // 縁取りの間にある透明ピクセルの中心を、各数字の切り出し境界にする。
                constexpr std::array<float, 4> edges {7.5f, 56.5f, 103.5f, 145.5f};
                const int frame = 3 - digit;
                sourceX         = edges[frame];
                sourceWidth     = edges[frame + 1] - sourceX;
                phase           = static_cast<float>(digit) - m_countdown;
            }
            else if (texture == m_goTexture)
            {
                const float elapsed = m_race ? static_cast<float>(m_race->GetTime()) : -m_countdown;
                phase               = elapsed / GO_SECONDS;
            }
            m_signalRenderer->SetUVRect(sourceX / textureWidth, 0.0f, sourceWidth / textureWidth, 1.0f);
            const float width                    = static_cast<float>(System::Window::GetWidth());
            const float height                   = static_cast<float>(System::Window::GetHeight());
            const float scale                    = (std::min)(width / 1280.0f, height / 720.0f);
            constexpr float SIGNAL_MAGNIFICATION = 2.0f;
            float signalScale                    = scale * SIGNAL_MAGNIFICATION;
            float x                              = 0.0f;
            float alpha                          = 1.0f;
            if (texture == m_finishTexture)
            {
                // ゴールカットの間、中央を軸に勢いよく拡大し、徐々に減速する。
                const float remaining = 1.0f - m_finishProgress;
                signalScale *= std::lerp(0.55f, 1.0f, 1.0f - remaining * remaining);
            }
            else
            {
                // 左から減速して中央で静止し、右へ加速しながら消える。
                constexpr float ENTER_END  = 0.24f;
                constexpr float EXIT_START = 0.64f;
                constexpr float EXIT_END   = 0.92f;
                const float entering       = 1.0f - std::clamp(phase / ENTER_END, 0.0f, 1.0f);
                const float exiting        = std::clamp((phase - EXIT_START) / (EXIT_END - EXIT_START), 0.0f, 1.0f);
                x                          = (exiting * exiting - entering * entering) * width * 0.35f;
                alpha                      = 1.0f - entering - exiting;
            }
            m_pTransform->SetScale(sourceWidth * signalScale, texture->GetHeight() * signalScale, 1.0f);
            m_pTransform->SetPosition(x, height * 0.25f - texture->GetHeight() * scale * 0.5f, 0.0f);
            m_signalRenderer->SetColor(1.0f, 1.0f, 1.0f, alpha);
            SetTexture(std::move(texture));
            m_signalRenderer->Activation();
        }

        /// <summary>
        /// 表示を有効にしたときにImGuiの描画を登録する
        /// </summary>
        void TimeAttackDisplay::OnEnable()
        {
            if (m_race)
            {
                System::UI::RegisterPanel(m_panelName,
                                          [this]()
                                          {
                                              DrawRaceHUD();
                                          });
            }
        }

        /// <summary>
        /// 非表示にするときと、シーン終了でオブジェクトが破棄されるときに描画を解除する
        /// </summary>
        void TimeAttackDisplay::OnDisable()
        {
            if (m_race)
            {
                System::UI::UnregisterPanel(m_panelName);
            }
        }

        /// <summary>
        /// 走行開始とゴールの合図に使用するテクスチャを設定する
        /// </summary>
        /// <param name="countdown">カウントダウンの数字</param>
        /// <param name="go">開始の合図</param>
        /// <param name="finish">ゴールの合図（フリーランでは未使用）</param>
        void TimeAttackDisplay::SetTextures(std::shared_ptr<const Graphics::Assets::Texture> countdown,
                                            std::shared_ptr<const Graphics::Assets::Texture> go,
                                            std::shared_ptr<const Graphics::Assets::Texture> finish)
        {
            if (!countdown || !go || (m_race && !finish))
            {
                throw std::runtime_error("Failed to initialize race signal textures");
            }
            m_countdownTexture = std::move(countdown);
            m_goTexture        = std::move(go);
            m_finishTexture    = std::move(finish);
        }

        /// <summary>
        /// ロード画面が出ている間はHUDを隠し、生成時に渡された走行情報を描画する
        /// </summary>
        void TimeAttackDisplay::DrawRaceHUD() const
        {
            using namespace TimeAttackCanvas;
            if (!IsActive() || !IsExistence() || API::Scene().GetTransitionLoadHandle().pStatus || m_race->GetState() != StageManager::State::Running)
            {
                return;
            }
            // ポーズ中は計測表示もゲーム画面と一緒に暗くする。
            auto* viewport     = ImGui::GetMainViewport();
            const float margin = FreeRunPanelStyle::HUD_MARGIN * FreeRunPanelStyle::CalculateScale(*viewport);
            const Canvas ui {.view   = viewport,
                             .origin = {viewport->WorkPos.x + margin, viewport->WorkPos.y + margin},
                             .draw   = ImGui::GetBackgroundDrawList(viewport)};
            if (ui.scale <= 0.0f)
            {
                return;
            }
            ui.DrawCard(0, 0, 236, 135);
            ui.Text(ui.Point(20, 10), 23, HEADING, m_stageLabel);
            ui.DrawSeparator(20, 216, 38);
            ui.DrawTime(ui.Point(20, 40), 48, WHITE, m_race->GetTime());
            ui.Text(ui.Point(20, 98), CHECKPOINT_FONT_SIZE, MUTED, "CHECKPOINT");
            DrawCheckPointCount(ui, *m_race);
        }
    }  // namespace Object
}  // namespace Game
