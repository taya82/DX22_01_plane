//インクルード=================================================
#include "TitleLogo.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "Engine/API/AudioManagerAPI.h"
#include "Engine/API/TimerAPI.h"
#include "Engine/Game/Component/SpriteRenderer.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        namespace
        {
            const std::string START_TEXT = "StartText";

            constexpr float LOGO_START_Y             = 500.0f;
            constexpr float LOGO_TARGET_Y            = 150.0f;
            constexpr float START_TEXT_FADE_DELAY    = 1.0f;  // ロゴ到着からフェードイン開始までの時間（秒）
            constexpr float START_TEXT_FADE_DURATION = 1.0f;  // フェードイン時間（秒）
            constexpr float START_TEXT_MIN_ALPHA     = 0.0f;  // 待機中の最低不透明度（0～1）
            constexpr float START_TEXT_MAX_ALPHA     = 1.0f;  // 待機中の最高不透明度（0～1）
            constexpr float START_TEXT_PULSE_PERIOD  = 2.4f;  // 明滅が一巡する時間（秒）
            constexpr float FADE_OUT_DELAY           = 1.0f;  // FadeOutの呼び出しからフェードアウト開始までの待ち時間（秒）
            constexpr float FADE_DURATION            = 0.25f;  // ロゴとスタート案内のフェード時間（秒）
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="layer">レイヤー</param>
        /// <param name="scene">所属シーン</param>
        TitleLogo::TitleLogo(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            UIObject(layer, scene),
            m_state(State::Waiting),
            m_logoPosY(LOGO_START_Y),
            m_introTime(0.0f),
            m_startTextTime(-START_TEXT_FADE_DELAY),
            m_fadeTime(0.0f)
        {}

        /// <summary>
        /// ロゴとスタート案内をそれぞれの表示位置に配置する
        /// </summary>
        void TitleLogo::OnAwake()
        {
            UIObject::OnAwake();

            m_logoRenderer = FindSpriteRenderer(DEFAULT_SPRITE);
            UpdateLogoPosition();

            m_startTextRenderer = AddSpriteRenderer(START_TEXT);
            if (m_startTextRenderer)
            {
                m_startTextRenderer->SetLocalTransform(DSMath::Matrix::CreateScale(289.0f, 37.0f, 1.0f)
                                                       * DSMath::Matrix::CreateTranslation(0.0f, -150.0f, 0.0f));
                m_startTextRenderer->SetColor(1.0f, 1.0f, 1.0f, 0.0f);
            }
        }

        /// <summary>
        /// ロゴを降下させ、到着後にスタート案内を明滅させる
        /// </summary>
        void TitleLogo::Update()
        {
            UIObject::Update();
            if (m_state == State::FadingOut || m_state == State::FadingIn)
            {
                UpdateFade(API::Timer().GetDeltaTime());
                return;
            }
            if (m_state != State::Intro && m_state != State::Ready)
            {
                return;
            }

            const float deltaTime = API::Timer().GetDeltaTime();
            if (m_state == State::Intro)
            {
                m_introTime += deltaTime;
                if (m_introTime < 2.0f)
                {
                    return;
                }

                m_logoPosY = (std::max)(LOGO_TARGET_Y, m_logoPosY - 500.0f * deltaTime);
                UpdateLogoPosition();
                if (m_logoPosY <= LOGO_TARGET_Y)
                {
                    m_state = State::Ready;
                    API::Audio().Play("TitleBGM");
                }
            }

            if (!m_startTextRenderer || m_logoPosY > LOGO_TARGET_Y)
            {
                return;
            }

            m_startTextTime += deltaTime;
            if (m_startTextTime < 0.0f)
            {
                return;
            }

            float alpha = START_TEXT_MAX_ALPHA;
            if (m_startTextTime < START_TEXT_FADE_DURATION)
            {
                alpha *= m_startTextTime / START_TEXT_FADE_DURATION;
            }
            else if (START_TEXT_PULSE_PERIOD > 0.0f)
            {
                const float phase = (m_startTextTime - START_TEXT_FADE_DURATION) / START_TEXT_PULSE_PERIOD;
                const float pulse = 0.5f * (1.0f + std::cos(DirectX::XM_2PI * phase));
                alpha             = START_TEXT_MIN_ALPHA + (START_TEXT_MAX_ALPHA - START_TEXT_MIN_ALPHA) * pulse;
            }
            m_startTextRenderer->SetColor(1.0f, 1.0f, 1.0f, alpha);
        }

        /// <summary>
        /// タイトルロゴのイントロを開始する
        /// </summary>
        void TitleLogo::StartIntro()
        {
            m_state = State::Intro;
        }

        /// <summary>
        /// 明滅を止めて不透明に揃え、待機のあとロゴとスタート案内をまとめて消す。準備完了のときだけ受け付ける
        /// </summary>
        void TitleLogo::FadeOut()
        {
            if (m_state != State::Ready)
            {
                return;
            }

            SetAlpha(1.0f);
            m_fadeTime = 0.0f;
            m_state    = State::FadingOut;
        }

        /// <summary>
        /// 非表示のロゴとスタート案内をフェードインさせる
        /// </summary>
        void TitleLogo::FadeIn()
        {
            if (m_state == State::Hidden)
            {
                m_fadeTime = 0.0f;
                m_state    = State::FadingIn;
            }
        }

        /// <summary>
        /// 降下の演出を飛ばし、ロゴを表示位置に置いたまま消した状態にする。以後はFadeInで表示できる
        /// </summary>
        void TitleLogo::Hide()
        {
            m_logoPosY = LOGO_TARGET_Y;
            UpdateLogoPosition();
            SetAlpha(0.0f);
            m_state = State::Hidden;
        }

        /// <summary>
        /// タイトルロゴが準備完了状態かどうかを返す
        /// </summary>
        /// <returns></returns>
        bool TitleLogo::IsReady() const
        {
            return m_state == State::Ready;
        }

        /// <summary>
        /// フェードアウトが完了し、ロゴが消えているかどうかを返す
        /// </summary>
        /// <returns>消えている場合は true</returns>
        bool TitleLogo::IsHidden() const
        {
            return m_state == State::Hidden;
        }

        /// <summary>
        /// ロゴとスタート案内のテクスチャを設定する
        /// </summary>
        /// <param name="logo">タイトルロゴ</param>
        /// <param name="startText">スタート案内</param>
        void TitleLogo::SetTextures(std::shared_ptr<const Graphics::Assets::TextureAsset> logo,
                                    std::shared_ptr<const Graphics::Assets::TextureAsset> startText)
        {
            SetTexture(std::move(logo));
            SetTexture(std::move(startText), START_TEXT);
        }

        /// <summary>
        /// ロゴの位置を更新する
        /// </summary>
        void TitleLogo::UpdateLogoPosition()
        {
            if (m_logoRenderer)
            {
                m_logoRenderer->SetLocalTransform(DSMath::Matrix::CreateScale(800.0f, 200.0f, 1.0f)
                                                  * DSMath::Matrix::CreateTranslation(0.0f, m_logoPosY, 0.0f));
            }
        }

        /// <summary>
        /// ロゴとスタート案内のフェードを進め、再表示後は案内の明滅を再開する内部関数
        /// </summary>
        /// <param name="deltaTime">経過時間（秒）</param>
        void TitleLogo::UpdateFade(float deltaTime)
        {
            m_fadeTime += deltaTime;
            const bool fadingOut = m_state == State::FadingOut;
            const float delay    = fadingOut ? FADE_OUT_DELAY : 0.0f;
            const float progress = std::clamp((m_fadeTime - delay) / FADE_DURATION, 0.0f, 1.0f);
            SetAlpha(fadingOut ? 1.0f - progress : progress);
            if (progress >= 1.0f)
            {
                if (fadingOut)
                {
                    m_state = State::Hidden;
                }
                else
                {
                    m_startTextTime = START_TEXT_FADE_DURATION;
                    m_state         = State::Ready;
                }
            }
        }

        /// <summary>
        /// ロゴとスタート案内の不透明度を揃える内部関数
        /// </summary>
        /// <param name="alpha">不透明度</param>
        void TitleLogo::SetAlpha(float alpha)
        {
            if (m_logoRenderer)
            {
                m_logoRenderer->SetColor(1.0f, 1.0f, 1.0f, alpha);
            }
            if (m_startTextRenderer)
            {
                m_startTextRenderer->SetColor(1.0f, 1.0f, 1.0f, alpha);
            }
        }
    }  // namespace Object
}  // namespace Game
