//インクルード=================================================
#include "StageSelectMenu.h"

#include <algorithm>

#include "Engine/API/AudioManagerAPI.h"
#include "Engine/API/InputManagerAPI.h"
#include "Engine/API/SceneManagerAPI.h"
#include "Engine/API/TimerAPI.h"
#include "Engine/Game/Component/SpriteRenderer.h"
#include "Engine/Game/Component/Transform.h"
#include "Engine/Game/Data/TimeAttackCanvas.h"
#include "Engine/Game/Scene/LoadScene.h"
#include "Engine/Game/Scene/SceneTypes.h"
#include "Engine/System/Debug/Logger.h"

namespace Game
{
    namespace Object
    {
        namespace
        {
            constexpr std::array<std::string_view, StageSelectMenu::STAGE_COUNT> DESTINATIONS {Scene::FREE_RUN_SCENE,
                                                                                               Scene::STAGE01_SCENE,
                                                                                               Scene::STAGE02_SCENE,
                                                                                               Scene::STAGE03_SCENE};

            constexpr float START_LOAD_DELAY = 3.5f;  // 入力からロード開始までの時間（秒）

            constexpr float MENU_FADE_TIME = 0.20f;   // メニューの開閉にかける時間（秒）
            constexpr float MENU_X         = 350.0f;  // 1280×720 の中央を原点とする UI 座標
            constexpr float MENU_SLIDE     = 24.0f;   // 表示時に右から移動する距離

            /// <summary>
            /// 先頭の項目はUIObjectが用意したスプライトを使用する
            /// </summary>
            std::string GetSpriteName(int index)
            {
                return index == 0 ? UIObject::DEFAULT_SPRITE : "Stage" + std::to_string(index);
            }

            /// <summary>
            /// 決定ボタンが押されたかどうかを判定する
            /// </summary>
            /// <returns>押された場合は true、それ以外は false</returns>
            bool ConfirmPressed()
            {
                return API::Input().IsKeyTrigger(VK_RETURN) || API::Input().IsButtonTrigger(XINPUT_A);
            }
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="layer">レイヤー</param>
        /// <param name="scene">所属しているシーン</param>
        /// <param name="screen">メニューを表示する画面</param>
        StageSelectMenu::StageSelectMenu(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene, Screen screen) :
            UIObject(layer, scene),
            m_screen(screen),
            m_state(State::Closed),
            m_stateTime(0.0f),
            m_selectedStage(0)
        {}

        /// <summary>
        /// 選択項目ごとのスプライトを準備し、メニューを非表示にする
        /// </summary>
        void StageSelectMenu::OnAwake()
        {
            UIObject::OnAwake();

            TimeAttackCanvas::RegisterFont();
            m_panelName = "StageSelectMenu##" + std::to_string(GetId());

            m_pTransform->SetScale(556.0f, 594.0f, 1.0f);
            for (int index = 0; index < STAGE_COUNT; ++index)
            {
                auto renderer = AddSpriteRenderer(GetSpriteName(index));
                if (renderer)
                {
                    renderer->Deactivation();
                    m_menuRenderers[index] = renderer;
                }
                else
                {
                    System::Debug::Logger::Warn("Failed to initialize stage selection sprite: ", index);
                }
            }
            SetMenuProgress(0.0f);
        }

        /// <summary>
        /// メニューを有効にしたときに説明文と自己ベストの描画を登録する
        /// </summary>
        void StageSelectMenu::OnEnable()
        {
            System::UI::RegisterPanel(m_panelName,
                                      [this]()
                                      {
                                          DrawSelectionDetail();
                                      });
        }

        /// <summary>
        /// 非表示またはシーン終了時に説明文と自己ベストの描画を解除する
        /// </summary>
        void StageSelectMenu::OnDisable()
        {
            System::UI::UnregisterPanel(m_panelName);
        }

        /// <summary>
        /// メニューの開閉、ステージ選択、ロード待ちを更新する
        /// </summary>
        void StageSelectMenu::Update()
        {
            UIObject::Update();

            const float deltaTime = API::Timer().GetDeltaTime();
            switch (m_state)
            {
                case State::Closed:
                    break;

                case State::Opening:
                case State::Closing:
                    UpdateMenuTransition(deltaTime);
                    break;

                case State::Selecting:
                    UpdateSelection();
                    break;

                case State::Loading:
                    m_stateTime += deltaTime;
                    if (m_screen == Screen::Result || m_stateTime >= START_LOAD_DELAY)
                    {
                        if (!m_loadHandle.pStatus)
                        {
                            m_loadHandle = API::Scene().LoadScene(DESTINATIONS[m_selectedStage], {Scene::LOAD_SCENE});
                        }

                        if (m_loadHandle.Get() == System::Scene::SceneLoadStatus::Failed)
                        {
                            m_loadHandle = {};
                            m_state      = State::Selecting;
                        }
                    }
                    break;
            }
        }

        /// <summary>
        /// 閉じているメニューを、先頭の項目を選んだ状態でスライド表示し始める
        /// </summary>
        void StageSelectMenu::Open()
        {
            if (m_state == State::Closed && m_menuRenderers[0])
            {
                // リザルト用のメニューはレース開始前に生成されるため、開くときに直前の記録を反映する。
                Data::BestTimeIO::Load(m_bestTimes);
                SelectStage(0);
                SetMenuProgress(0.0f);
                m_stateTime = 0.0f;
                m_state     = State::Opening;
            }
        }

        /// <summary>
        /// ステージの選択項目にテクスチャを設定する
        /// </summary>
        /// <param name="index">フリーランを0とする項目番号</param>
        /// <param name="texture">選択時に表示する画像</param>
        void StageSelectMenu::SetStageTexture(int index, std::shared_ptr<const Graphics::Assets::Texture> texture)
        {
            SetTexture(std::move(texture), GetSpriteName(index));
        }

        /// <summary>
        /// メニューをスライド表示し、閉じるときはフェードアウト後にキャンセルを通知する内部関数
        /// </summary>
        void StageSelectMenu::UpdateMenuTransition(float deltaTime)
        {
            m_stateTime += deltaTime;
            const float progress = std::clamp(m_stateTime / MENU_FADE_TIME, 0.0f, 1.0f);
            if (m_state == State::Opening)
            {
                SetMenuProgress(progress);
                if (progress >= 1.0f)
                {
                    m_state = State::Selecting;
                }
            }
            else
            {
                SetMenuAlpha(1.0f - progress);
                if (progress >= 1.0f)
                {
                    m_menuRenderers[m_selectedStage]->Deactivation();
                    m_state = State::Closed;
                    if (m_onCancel)
                    {
                        m_onCancel();
                    }
                }
            }
        }

        /// <summary>
        /// 上下で選択し、実装済みのステージを決定するとロード演出に進む内部関数
        /// </summary>
        void StageSelectMenu::UpdateSelection()
        {
            if (API::Input().IsKeyTrigger(VK_BACK) || API::Input().IsButtonTrigger(XINPUT_B))
            {
                if (m_onCancel)
                {
                    API::Audio().Play("UiBackSE");
                    if (m_screen == Screen::Title)
                    {
                        m_stateTime = 0.0f;
                        m_state     = State::Closing;
                    }
                    else
                    {
                        m_onCancel();
                    }
                }
                return;
            }

            const bool up   = API::Input().IsKeyTrigger(VK_UP) || API::Input().IsButtonTrigger(XINPUT_UP)
                              || API::Input().IsLeftAnalogStickTrigger(System::Input::StickDirection::UP);
            const bool down = API::Input().IsKeyTrigger(VK_DOWN) || API::Input().IsButtonTrigger(XINPUT_DOWN)
                              || API::Input().IsLeftAnalogStickTrigger(System::Input::StickDirection::DOWN);
            if (up != down)
            {
                const int next = (m_selectedStage + (down ? 1 : -1) + STAGE_COUNT) % STAGE_COUNT;
                SelectStage(next);
                if (m_selectedStage == next)
                {
                    API::Audio().Play("UiMoveSE");
                }
                return;
            }

            // 遷移先を登録済みの項目だけ開始できる。
            if (!DESTINATIONS[m_selectedStage].empty() && ConfirmPressed())
            {
                API::Audio().Play("UiConfirmSE");
                m_stateTime = 0.0f;
                m_state     = State::Loading;
            }
        }

        /// <summary>
        /// 初期化時に登録したレンダラーのうち、指定された1枚だけを表示する内部関数
        /// </summary>
        void StageSelectMenu::SelectStage(int index)
        {
            auto next = m_menuRenderers[index];
            if (!next)
            {
                return;
            }

            if (index != m_selectedStage)
            {
                m_menuRenderers[m_selectedStage]->Deactivation();
            }
            m_selectedStage = index;
            SetMenuAlpha(1.0f);
            next->Activation();
        }

        /// <summary>
        /// メニューの進行度を設定する内部関数
        /// </summary>
        /// <param name="progress">進行度</param>
        void StageSelectMenu::SetMenuProgress(float progress)
        {
            if (m_menuRenderers[m_selectedStage])
            {
                const float remaining = 1.0f - progress;
                m_pTransform->SetPosition(MENU_X + MENU_SLIDE * remaining * remaining, 0.0f, 0.0f);
                SetMenuAlpha(progress);
            }
        }

        /// <summary>
        /// 選択中の画像とその下段の文字に同じ不透明度を設定する
        /// </summary>
        /// <param name="alpha">不透明度</param>
        void StageSelectMenu::SetMenuAlpha(float alpha)
        {
            m_menuAlpha = alpha;
            m_menuRenderers[m_selectedStage]->SetColor(1.0f, 1.0f, 1.0f, alpha);
        }

        /// <summary>
        /// 選択中の項目名の下に、フリーランの説明文またはステージの自己ベストを表示する
        /// </summary>
        void StageSelectMenu::DrawSelectionDetail() const
        {
            using namespace TimeAttackCanvas;
            if (!IsActive() || !IsExistence() || m_state == State::Closed)
            {
                return;
            }

            // ImGuiの文字は暗転用スプライトより後に描画されるため、選択枠と同じ割合で文字色を暗くする。
            float brightness = 1.0f;
            if (const auto loadScene = API::Scene().FindScene<Scene::LoadScene>(Scene::LOAD_SCENE))
            {
                brightness -= loadScene->GetSourceFadeProgress();
                if (brightness <= 0.0f)
                {
                    return;
                }
            }

            // スプライトと同じ画面中央を原点にして、メニューの移動に追従する。
            auto* view = ImGui::GetMainViewport();
            const Canvas ui {.view = view, .origin = view->GetCenter(), .shadow = false};
            if (ui.scale <= 0.0f)
            {
                return;
            }

            // メニュー画像上の先頭行を基準に、説明文と自己ベストの位置を揃える [px]。
            constexpr float TEXTURE_WIDTH    = 912.0f;
            constexpr float TEXTURE_HEIGHT   = 988.0f;
            constexpr float DETAIL_X         = 93.0f;
            constexpr float DETAIL_Y         = 275.0f;
            constexpr float ROW_HEIGHT       = 168.0f;
            constexpr float DESCRIPTION_SIZE = 16.0f;
            constexpr float TIME_SIZE        = 32.0f;

            const auto position = m_pTransform->GetPosition();
            const auto size     = m_pTransform->GetScale();
            const float x       = position.x + (DETAIL_X / TEXTURE_WIDTH - 0.5f) * size.x;
            const float y       = ((DETAIL_Y + ROW_HEIGHT * m_selectedStage) / TEXTURE_HEIGHT - 0.5f) * size.y - position.y;
            const ImU32 color   = IM_COL32(static_cast<int>(32 * brightness),
                                           static_cast<int>(30 * brightness),
                                           static_cast<int>(27 * brightness),
                                           static_cast<int>(m_menuAlpha * 255.0f));
            if (m_selectedStage == 0)
            {
                // 英数字と日本語の字面の中心を揃える。
                ui.Text(ui.Point(x, y - DESCRIPTION_SIZE * 0.5f + 2.0f), DESCRIPTION_SIZE, color, "自由に走って足回りを試そう");
                return;
            }

            ImVec2 cursor = ui.Point(x, y - TIME_SIZE * 0.5f);
            ui.Text(cursor, TIME_SIZE, color, "BEST");
            cursor.x += ui.TextWidth(TIME_SIZE, "BEST") + 16.0f * ui.scale;

            const auto it = m_bestTimes.find(DESTINATIONS[m_selectedStage]);
            if (it != m_bestTimes.end())
            {
                ui.DrawTime(cursor, TIME_SIZE, color, it->second);
            }
            else
            {
                ui.Text(cursor, TIME_SIZE, color, "NO RECORD");
            }
        }
    }  // namespace Object
}  // namespace Game
