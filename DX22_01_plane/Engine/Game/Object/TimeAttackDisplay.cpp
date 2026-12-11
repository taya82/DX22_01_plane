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
#include "Engine/Game/Data/TimeAttackCanvas.h"
#include "Engine/Graphics/Assets/AssetLoader.h"
#include "Engine/Graphics/Assets/TextureAsset.h"
#include "Engine/System/UI/Renderer.h"
#include "Engine/System/Window/Window.h"
#include "StageManager.h"

// API
#include "Engine/API/SceneManagerAPI.h"

namespace Game
{
    namespace Object
    {
        const std::string TimeAttackDisplay::COUNTDOWN_TEXTURE = "Assets/Sprite/CountdownText.png";
        const std::string TimeAttackDisplay::GO_TEXTURE        = "Assets/Sprite/GOText.png";
        const std::string TimeAttackDisplay::FINISH_TEXTURE    = "Assets/Sprite/FINISHText.png";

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
            m_signalRenderer   = FindSpriteRenderer(DEFAULT_SPRITE);
            m_countdownTexture = Graphics::Assets::GetLoadedTexture(COUNTDOWN_TEXTURE);
            m_goTexture        = Graphics::Assets::GetLoadedTexture(GO_TEXTURE);
            if (m_race)
            {
                m_finishTexture = Graphics::Assets::GetLoadedTexture(FINISH_TEXTURE);
                m_panelName     = "TimeAttackDisplay##" + std::to_string(GetId());
                TimeAttackCanvas::RegisterFont();
            }
            if (!m_signalRenderer || !m_countdownTexture || !m_goTexture || (m_race && !m_finishTexture))
            {
                throw std::runtime_error("Failed to initialize race signal sprite");
            }
            m_signalRenderer->Deactivation();
        }

        /// <summary>
        /// 画面上部に現在の合図を表示する。数字のコマは左から3、2、1の順。
        /// </summary>
        void TimeAttackDisplay::LateUpdate()
        {
            UIObject::LateUpdate();
            std::shared_ptr<const Graphics::Assets::TextureAsset> texture;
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

            const float textureWidth = static_cast<float>(texture->GetWidth());
            float sourceWidth = textureWidth;
            float sourceX     = 0.0f;
            if (texture == m_countdownTexture)
            {
                // 縁取りの間にある透明ピクセルの中心を、各数字の切り出し境界にする。
                constexpr std::array<float, 4> edges {7.5f, 56.5f, 103.5f, 145.5f};
                const int frame = 3 - std::clamp(static_cast<int>(std::ceil(m_countdown)), 1, 3);
                sourceX         = edges[frame];
                sourceWidth     = edges[frame + 1] - sourceX;
            }
            m_signalRenderer->SetUVRect(sourceX / textureWidth, 0.0f, sourceWidth / textureWidth, 1.0f);
            const float width  = static_cast<float>(System::Window::GetWidth());
            const float height = static_cast<float>(System::Window::GetHeight());
            const float scale  = (std::min)(width / 1280.0f, height / 720.0f);
            constexpr float SIGNAL_MAGNIFICATION = 2.0f;
            const float signalScale = scale * SIGNAL_MAGNIFICATION;
            m_pTransform->SetScale(sourceWidth * signalScale, texture->GetHeight() * signalScale, 1.0f);
            m_pTransform->SetPosition(0.0f, height * 0.25f - texture->GetHeight() * scale * 0.5f, 0.0f);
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
        /// ロード画面が出ている間はHUDを隠し、生成時に渡された走行情報を描画する
        /// </summary>
        void TimeAttackDisplay::DrawRaceHUD() const
        {
            using namespace TimeAttackCanvas;
            if (!IsActive() || !IsExistence() || API::Scene().GetTransitionLoadHandle().pStatus || m_race->GetState() != StageManager::State::Running)
            {
                return;
            }
            const Canvas ui;
            if (ui.scale <= 0.0f)
            {
                return;
            }
            ui.DrawCard(28, 24, 264, 159);
            ui.Text(ui.Point(48, 34), 23, HEADING, m_stageLabel);
            ui.DrawSeparator(48, 244, 62);
            ui.DrawTime(ui.Point(48, 64), 48, WHITE, m_race->GetTime());
            ui.Text(ui.Point(48, 122), 23, MUTED, "CHECKPOINT");
            ui.Text(ui.Point(176, 122), 23, WHITE, std::format("{} / {}", m_race->GetPassedCount(), m_race->GetCheckPointCount()));
        }
    }  // namespace Object
}  // namespace Game
