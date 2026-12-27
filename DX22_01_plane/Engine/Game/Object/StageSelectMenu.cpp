//インクルード=================================================
#include "StageSelectMenu.h"

#include <algorithm>

#include "Engine/API/AudioManagerAPI.h"
#include "Engine/API/InputManagerAPI.h"
#include "Engine/API/SceneManagerAPI.h"
#include "Engine/API/TimerAPI.h"
#include "Engine/Game/Component/SpriteRenderer.h"
#include "Engine/Game/Component/Transform.h"
#include "Engine/Game/Scene/SceneTypes.h"
#include "Engine/Graphics/Assets/AssetLoader.h"
#include "Engine/System/Debug/Logger.h"

namespace Game
{
    namespace Object
    {
        const std::array<std::string, StageSelectMenu::STAGE_COUNT> StageSelectMenu::MENU_SPRITES {"Assets/Sprite/StageSelect/FreeRun.png",
                                                                                                   "Assets/Sprite/StageSelect/Stage01.png",
                                                                                                   "Assets/Sprite/StageSelect/Stage02.png",
                                                                                                   "Assets/Sprite/StageSelect/Stage03.png"};
        const std::array<std::string, StageSelectMenu::STAGE_COUNT> StageSelectMenu::RESULT_MENU_SPRITES {
            "Assets/Sprite/StageSelectInResult/FreeRun.png",
            "Assets/Sprite/StageSelectInResult/Stage01.png",
            "Assets/Sprite/StageSelectInResult/Stage02.png",
            "Assets/Sprite/StageSelectInResult/Stage03.png"};

        namespace
        {
            constexpr std::array<std::string_view, StageSelectMenu::STAGE_COUNT> DESTINATIONS {Scene::FREE_RUN_SCENE,
                                                                                               Scene::STAGE01_SCENE,
                                                                                               Scene::STAGE02_SCENE,
                                                                                               Scene::STAGE03_SCENE};

            constexpr float START_LOAD_DELAY = 3.5f;  // 入力からロード開始までの時間（秒）

            constexpr float MENU_FADE_TIME  = 0.20f;   // メニューの開閉にかける時間（秒）
            constexpr float MENU_X          = 350.0f;  // 1280×720 の中央を原点とする UI 座標
            constexpr float MENU_SLIDE      = 24.0f;   // 表示時に右から移動する距離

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

            m_pTransform->SetScale(556.0f, 594.0f, 1.0f);
            const auto& sprites = m_screen == Screen::Result ? RESULT_MENU_SPRITES : MENU_SPRITES;
            for (int index = 0; index < STAGE_COUNT; ++index)
            {
                const auto& path = sprites[index];
                const auto& name = index == 0 ? DEFAULT_SPRITE : path;
                auto renderer    = AddSpriteRenderer(name);
                if (renderer)
                {
                    SetTexture(Graphics::Assets::GetLoadedTexture(path), name);
                    renderer->Deactivation();
                    m_menuRenderers[index] = renderer;
                }
                else
                {
                    System::Debug::Logger::Warn("Failed to initialize stage selection sprite: ", path);
                }
            }
            SetMenuProgress(0.0f);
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
                SelectStage(0);
                SetMenuProgress(0.0f);
                m_stateTime = 0.0f;
                m_state     = State::Opening;
            }
        }

        /// <summary>
        /// メニューをスライド表示し、閉じるときはフェードアウト後にキャンセルを通知する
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
                auto renderer = m_menuRenderers[m_selectedStage];
                renderer->SetColor(1.0f, 1.0f, 1.0f, 1.0f - progress);
                if (progress >= 1.0f)
                {
                    renderer->Deactivation();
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
            next->SetColor(1.0f, 1.0f, 1.0f, 1.0f);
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
                m_menuRenderers[m_selectedStage]->SetColor(1.0f, 1.0f, 1.0f, progress);
            }
        }
    }  // namespace Object
}  // namespace Game
