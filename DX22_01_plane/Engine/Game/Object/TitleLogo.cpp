//インクルード=================================================
#include "TitleLogo.h"

#include <algorithm>
#include <cmath>

#include "Engine/API/TimerAPI.h"
#include "Engine/Game/Component/SpriteRenderer.h"
#include "Engine/Graphics/Assets/AssetLoader.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        const std::string TitleLogo::TITLE_TEXT = "Assets/Sprite/TitleText.png";
        const std::string TitleLogo::START_TEXT = "Assets/Sprite/StartText.png";

        namespace
        {
            constexpr float LOGO_START_Y             = 500.0f;
            constexpr float LOGO_TARGET_Y            = 150.0f;
            constexpr float START_TEXT_FADE_DELAY    = 1.0f;  // ロゴ到着からフェードイン開始までの時間（秒）
            constexpr float START_TEXT_FADE_DURATION = 1.0f;  // フェードイン時間（秒）
            constexpr float START_TEXT_MIN_ALPHA     = 0.0f;  // 待機中の最低不透明度（0～1）
            constexpr float START_TEXT_MAX_ALPHA     = 1.0f;  // 待機中の最高不透明度（0～1）
            constexpr float START_TEXT_PULSE_PERIOD  = 2.4f;  // 明滅が一巡する時間（秒）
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
            m_startTextTime(-START_TEXT_FADE_DELAY)
        {}

        /// <summary>
        /// ロゴとスタート案内をそれぞれの表示位置に配置する
        /// </summary>
        void TitleLogo::OnAwake()
        {
            UIObject::OnAwake();

            m_logoRenderer = FindSpriteRenderer(DEFAULT_SPRITE);
            SetTexture(Graphics::Assets::GetLoadedTexture(TITLE_TEXT));
            UpdateLogoPosition();

            m_startTextRenderer = AddSpriteRenderer(START_TEXT);
            if (m_startTextRenderer)
            {
                SetTexture(Graphics::Assets::GetLoadedTexture(START_TEXT), START_TEXT);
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
            if (m_state != State::Intro && m_state != State::Ready)
            {
                return;
            }

            const float deltaTime = API::Timer().GetDeltaTime();
            if (m_state == State::Intro)
            {
                if (m_logoPosY <= LOGO_TARGET_Y)
                {
                    m_state = State::Ready;
                }
                else
                {
                    m_introTime += deltaTime;
                    if (m_introTime < 2.0f)
                    {
                        return;
                    }

                    m_logoPosY = (std::max)(LOGO_TARGET_Y, m_logoPosY - 500.0f * deltaTime);
                    UpdateLogoPosition();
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
        /// メニューへの切り替え中は明滅を止め、両方の不透明度を揃える
        /// </summary>
        /// <param name="alpha">不透明度</param>
        void TitleLogo::SetTransitionAlpha(float alpha)
        {
            m_state = State::Transition;
            if (m_logoRenderer)
            {
                m_logoRenderer->SetColor(1.0f, 1.0f, 1.0f, alpha);
            }
            if (m_startTextRenderer)
            {
                m_startTextRenderer->SetColor(1.0f, 1.0f, 1.0f, alpha);
            }
        }

        /// <summary>
        /// タイトルロゴを元の状態に戻す
        /// </summary>
        void TitleLogo::Restore()
        {
            SetTransitionAlpha(1.0f);
            m_startTextTime = START_TEXT_FADE_DURATION;
            m_state         = State::Ready;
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
    }  // namespace Object
}  // namespace Game
