//インクルード=================================================
#include "LoadSceneObject.h"

#include <algorithm>
#include <cmath>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Game/Component/Animator2D.h"
#include "Engine/Game/Component/SpriteRenderer.h"
#include "Engine/Game/Data/AnimationClip2D.h"
#include "Engine/System/Window/Window.h"

// API
#include "Engine/API/TimerAPI.h"

namespace Game
{
    namespace Object
    {
        namespace
        {
            const std::string CAR                          = "Car";
            const std::string DUST                         = "Dust";
            const std::string TRAVEL_TEXT                  = "TravelText";
            const std::string FADE                         = "Fade";
            const std::array<std::string, 2> GROUND_STRIPS = {"GroundLeft", "GroundRight"};
            const std::array<std::string, 2> PEBBLE_STRIPS = {"PebblesLeft", "PebblesRight"};
            const Data::AnimationClip2D RUN_CLIP("Run", 0, 5, 12.0f, true);
            const Data::AnimationClip2D TRAVEL_TEXT_CLIP("TravelText", 0, 3, 2.5f, true);
            constexpr float FADE_DURATION         = 1.0f;
            constexpr float CAR_DISPLAY_DELAY     = 1.0f;  // 暗転完了から車が現れ始めるまでの秒数
            constexpr float REVEAL_DURATION       = 0.3f;
            constexpr float DRIVING_START         = FADE_DURATION + CAR_DISPLAY_DELAY;
            constexpr float REVEAL_END            = DRIVING_START + REVEAL_DURATION;
            constexpr float MIN_LOADING_DURATION  = 5.0f;  // ロード画面の開始から終了フェードまでの最短秒数
            constexpr float EXIT_FADE_DURATION    = 1.0f;
            constexpr float GAME_FADE_IN_DURATION = 1.0f;
            constexpr float SCROLL_SPEED          = 0.22f;  // 1秒あたりに移動する画面幅
        }  // namespace

        /// <summary>
        /// ロード画面のUIを初期化する
        /// </summary>
        LoadSceneObject::LoadSceneObject(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            UIObject(layer, scene),
            m_fadeTime(0.0f),
            m_exitFadeTime(0.0f),
            m_gameFadeInTime(0.0f),
            m_groundScroll(0.0f)
        {}

        /// <summary>
        /// 暗転用の背景と走行アニメーションのスプライトを用意する
        /// </summary>
        void LoadSceneObject::OnAwake()
        {
            UIObject::OnAwake();

            if (m_desertRenderer = FindSpriteRenderer(DEFAULT_SPRITE))
            {
                constexpr float BACKGROUND_BRIGHTNESS = 0.00f;
                m_desertRenderer->SetColor(BACKGROUND_BRIGHTNESS, BACKGROUND_BRIGHTNESS, BACKGROUND_BRIGHTNESS, 1.0f);
                m_desertRenderer->Deactivation();
            }

            for (size_t i = 0; i < m_pebbleRenderers.size(); ++i)
            {
                if (m_groundRenderers[i] = AddSpriteRenderer(GROUND_STRIPS[i]))
                {
                    m_groundRenderers[i]->Deactivation();
                }
                if (m_pebbleRenderers[i] = AddSpriteRenderer(PEBBLE_STRIPS[i]))
                {
                    // 岩盤に合わせて黄土色に寄せ、明るい面で石の輪郭を残す。
                    m_pebbleRenderers[i]->SetColor(1.0f, 0.80f, 0.52f, 1.0f);
                    m_pebbleRenderers[i]->Deactivation();
                }
            }

            if (m_dustRenderer = AddSpriteRenderer(DUST))
            {
                m_dustRenderer->SetColor(1.0f, 0.83f, 0.61f, 0.86f);
                DivideSprite(RUN_CLIP.GetFrameCount(), 1, DUST);
                m_dustRenderer->Deactivation();

                if (m_dustAnimator = AddComponent<Component::Animator2D>(m_dustRenderer))
                {
                    m_dustAnimator->AddClip(RUN_CLIP);
                }
            }
            if (m_carRenderer = AddSpriteRenderer(CAR))
            {
                DivideSprite(RUN_CLIP.GetFrameCount(), 1, CAR);
                m_carRenderer->Deactivation();

                if (m_carAnimator = AddComponent<Component::Animator2D>(m_carRenderer))
                {
                    m_carAnimator->AddClip(RUN_CLIP);
                }
            }

            if (m_travelTextRenderer = AddSpriteRenderer(TRAVEL_TEXT))
            {
                DivideSprite(TRAVEL_TEXT_CLIP.GetFrameCount(), 1, TRAVEL_TEXT);
                m_travelTextRenderer->Deactivation();

                if (m_travelTextAnimator = AddComponent<Component::Animator2D>(m_travelTextRenderer))
                {
                    m_travelTextAnimator->AddClip(TRAVEL_TEXT_CLIP);
                }
            }

            // 暗転用の黒を最後に登録して、背景と車の手前に描画する。
            if (m_fadeRenderer = AddSpriteRenderer(FADE))
            {
                m_fadeRenderer->SetColor(0.0f, 0.0f, 0.0f, 0.0f);
            }
            UpdateSpriteLayout();
        }

        /// <summary>
        /// 暗転が完了したら車と砂埃を同じコマで再生する
        /// </summary>
        void LoadSceneObject::Update()
        {
            UIObject::Update();
            const float deltaTime = API::Timer().GetDeltaTime();
            if (m_fadeTime < DRIVING_START)
            {
                m_fadeTime = (std::min)(m_fadeTime + deltaTime, DRIVING_START);
                if (m_fadeRenderer)
                {
                    m_fadeRenderer->SetColor(0.0f, 0.0f, 0.0f, GetSourceFadeProgress());
                }
                if (m_fadeTime >= DRIVING_START)
                {
                    StartDriving();
                }
            }
            else
            {
                m_groundScroll = std::fmod(m_groundScroll + deltaTime * SCROLL_SPEED, 1.0f);
                if (m_fadeTime < REVEAL_END)
                {
                    m_fadeTime = (std::min)(m_fadeTime + deltaTime, REVEAL_END);
                    if (m_fadeRenderer)
                    {
                        m_fadeRenderer->SetColor(0.0f, 0.0f, 0.0f, (REVEAL_END - m_fadeTime) / REVEAL_DURATION);
                        if (m_fadeTime >= REVEAL_END)
                        {
                            m_fadeRenderer->Deactivation();
                        }
                    }
                }
                else if (m_fadeTime < MIN_LOADING_DURATION)
                {
                    m_fadeTime = (std::min)(m_fadeTime + deltaTime, MIN_LOADING_DURATION);
                }
            }
            UpdateSpriteLayout();
        }

        /// <summary>
        /// 走行演出を表示した後に画面全体を暗転させる。完全に黒く描画した次のフレームでtrueを返す
        /// </summary>
        bool LoadSceneObject::UpdateExitFade()
        {
            if (m_fadeTime < (std::max)(MIN_LOADING_DURATION, REVEAL_END))
            {
                return false;
            }
            if (!m_fadeRenderer || m_exitFadeTime >= EXIT_FADE_DURATION)
            {
                return true;
            }

            m_exitFadeTime = (std::min)(m_exitFadeTime + API::Timer().GetDeltaTime(), EXIT_FADE_DURATION);
            m_fadeRenderer->Activation();
            m_fadeRenderer->SetColor(0.0f, 0.0f, 0.0f, m_exitFadeTime / EXIT_FADE_DURATION);
            return false;
        }

        /// <summary>
        /// 切り替え済みのゲーム画面を黒から徐々に表示する。
        /// </summary>
        bool LoadSceneObject::UpdateGameFadeIn()
        {
            if (!m_fadeRenderer)
            {
                return true;
            }

            if (m_gameFadeInTime == 0.0f)
            {
                // 背景や車が残ると、黒を薄くしてもゲーム画面が見えない。
                SetLoadingSpritesVisible(false);
            }
            m_gameFadeInTime  = (std::min)(m_gameFadeInTime + API::Timer().GetDeltaTime(), GAME_FADE_IN_DURATION);
            const float alpha = 1.0f - m_gameFadeInTime / GAME_FADE_IN_DURATION;
            m_fadeRenderer->SetColor(0.0f, 0.0f, 0.0f, alpha);
            return m_gameFadeInTime >= GAME_FADE_IN_DURATION;
        }

        /// <summary>
        /// 遷移元の画面の暗転率を返す。ロード演出が始まっても暗転完了後は1のままにする
        /// </summary>
        float LoadSceneObject::GetSourceFadeProgress() const
        {
            return (std::min)(m_fadeTime / FADE_DURATION, 1.0f);
        }

        /// <summary>
        /// ロード画面で使うテクスチャをまとめて登録する
        /// </summary>
        /// <param name="textures"></param>
        void LoadSceneObject::SetTextures(const Textures& textures)
        {
            SetTexture(textures.background);
            SetTexture(textures.background, FADE);
            for (const auto& name : GROUND_STRIPS)
            {
                SetTexture(textures.ground, name);
            }
            for (const auto& name : PEBBLE_STRIPS)
            {
                SetTexture(textures.pebbles, name);
            }
            SetTexture(textures.dust, DUST);
            SetTexture(textures.car, CAR);
            SetTexture(textures.travelText, TRAVEL_TEXT);
        }

        /// <summary>
        /// 暗転後の待ち時間が経過したら砂漠を表示し、車と砂埃を先頭のコマから再生する内部関数
        /// </summary>
        void LoadSceneObject::StartDriving()
        {
            SetLoadingSpritesVisible(true);
            if (m_dustAnimator)
            {
                m_dustAnimator->Play(RUN_CLIP.clipName);
            }
            if (m_carAnimator)
            {
                m_carAnimator->Play(RUN_CLIP.clipName);
            }
            if (m_travelTextAnimator)
            {
                m_travelTextAnimator->Play(TRAVEL_TEXT_CLIP.clipName);
            }
        }

        /// <summary>
        /// 黒いフェード幕を除く、ロード演出の表示を切り替える。
        /// </summary>
        void LoadSceneObject::SetLoadingSpritesVisible(bool visible)
        {
            for (auto renderer : {m_desertRenderer,
                                  m_groundRenderers[0],
                                  m_groundRenderers[1],
                                  m_pebbleRenderers[0],
                                  m_pebbleRenderers[1],
                                  m_dustRenderer,
                                  m_carRenderer,
                                  m_travelTextRenderer})
            {
                if (!renderer)
                {
                    continue;
                }
                if (visible)
                {
                    renderer->Activation();
                }
                else
                {
                    renderer->Deactivation();
                }
            }
        }

        /// <summary>
        /// 背景を画面全体に広げ、後輪の接地点を基準に車と砂埃を右下へ配置する内部関数
        /// </summary>
        void LoadSceneObject::UpdateSpriteLayout()
        {
            const float width  = static_cast<float>(System::Window::GetWidth());
            const float height = static_cast<float>(System::Window::GetHeight());
            const float scale  = (std::min)(width / 1280.0f, height / 720.0f);
            const float pixel  = 0.54f * scale;
            const float margin = 24.0f * scale;

            if (m_travelTextRenderer)
            {
                const float textHeight = 54.0f * scale;
                const float textWidth  = textHeight * (574.0f / 73.0f);
                const float x          = width * 0.5f - margin - textWidth * 0.5f;
                const float y          = height * 0.5f - margin - textHeight * 0.5f;
                m_travelTextRenderer->SetLocalTransform(Common::Math::Matrix::CreateScale(textWidth, textHeight, 1.0f)
                                                        * Common::Math::Matrix::CreateTranslation(x, y, -5.2f));
            }

            if (m_fadeRenderer)
            {
                m_fadeRenderer->SetLocalTransform(Common::Math::Matrix::CreateScale(width, height, 1.0f)
                                                  * Common::Math::Matrix::CreateTranslation(0.0f, 0.0f, -5.3f));
            }
            if (m_desertRenderer)
            {
                // 縦横比を維持して、画面全体を背景で覆う。
                constexpr float ASPECT = 1672.0f / 941.0f;
                const float bgWidth    = (std::max)(width, height * ASPECT);
                m_desertRenderer->SetLocalTransform(Common::Math::Matrix::CreateScale(bgWidth, bgWidth / ASPECT, 1.0f)
                                                    * Common::Math::Matrix::CreateTranslation(0.0f, 0.0f, -5.0f));
            }

            // 右端に砂埃の幅を確保する。接地点は車のコマ内で (396, 247)、砂埃のコマ内で (3, 90)。
            const float contactX = width * 0.5f - margin - (192.0f - 3.0f) * pixel;
            const float contactY = -height * 0.5f + margin + (256.0f - 247.0f) * pixel;
            // 地面と小石の帯を同じ位置で折り返してスクロールさせる。
            for (size_t i = 0; i < m_pebbleRenderers.size(); ++i)
            {
                const float x = (m_groundScroll - static_cast<float>(i)) * width;
                if (m_groundRenderers[i])
                {
                    // 高さ64pxの地面画像の上から28pxをタイヤの接地点に合わせる。
                    m_groundRenderers[i]->SetLocalTransform(Common::Math::Matrix::CreateScale(width, 64.0f * scale, 1.0f)
                                                            * Common::Math::Matrix::CreateTranslation(x, contactY - 4.0f * scale, -5.025f));
                }
                if (m_pebbleRenderers[i])
                {
                    m_pebbleRenderers[i]->SetLocalTransform(Common::Math::Matrix::CreateScale(width, 40.0f * scale, 1.0f)
                                                            * Common::Math::Matrix::CreateTranslation(x, contactY, -5.05f));
                }
            }
            if (m_dustRenderer)
            {
                const float x = contactX + (96.0f - 3.0f) * pixel;
                const float y = contactY + (90.0f - 48.0f) * pixel;
                m_dustRenderer->SetLocalTransform(Common::Math::Matrix::CreateScale(192.0f * pixel, 96.0f * pixel, 1.0f)
                                                  * Common::Math::Matrix::CreateTranslation(x, y, -5.1f));
            }
            if (m_carRenderer)
            {
                const float x = contactX + (256.0f - 396.0f) * pixel;
                const float y = contactY + (247.0f - 128.0f) * pixel;
                m_carRenderer->SetLocalTransform(Common::Math::Matrix::CreateScale(512.0f * pixel, 256.0f * pixel, 1.0f)
                                                 * Common::Math::Matrix::CreateTranslation(x, y, -5.2f));
            }
        }
    }  // namespace Object
}  // namespace Game
