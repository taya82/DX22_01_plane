//インクルード=================================================
#include "Animator2D.h"

#include <cmath>

#include "SpriteRenderer.h"
#include "engine/game/object/GameObject.h"
#include "engine/system/Debug/Logger.h"

// API
#include "engine/api/TimerAPI.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="owner">所属するゲームオブジェクト</param>
        Animator2D::Animator2D(Game::Object::GameObject& owner, my::observer_ptr<SpriteRenderer> renderer) :
            Component(owner),
            m_currentTime(0.0f),
            m_isPlaying(false),
            m_pRenderer(renderer)
        {}

        /// <summary>
        /// 再生対象が指定されていない場合は、所有者のスプライトレンダラーを取得する
        /// </summary>
        void Animator2D::OnAwake()
        {
            if (m_pRenderer || !m_owner)
            {
                return;
            }

            m_pRenderer = m_owner->FindComponent<SpriteRenderer>();
            if (!m_pRenderer)
            {
                System::Debug::Logger::Warn("Animator2D component requires a SpriteRenderer component to function properly.");
            }
        }

        /// <summary>
        /// アニメーションクリップを登録する
        /// </summary>
        /// <param name="clip">追加したいクリップ</param>
        void Animator2D::AddClip(const Data::AnimationClip2D& clip)
        {
            m_clips.try_emplace(clip.clipName, clip);
        }

        /// <summary>
        /// クリップ登録を簡易化するヘルパー関数
        /// </summary>
        /// <param name="name">クリップの名前</param>
        /// <param name="start">開始するフレーム番号</param>
        /// <param name="end">終了するフレーム番号</param>
        /// <param name="rate">一秒あたりのフレーム再生速度</param>
        /// <param name="isLoop">ループさせるかどうか</param>
        void Animator2D::AddClip(const std::string& name, int start, int end, float rate, bool isLoop)
        {
            AddClip(Data::AnimationClip2D(name, start, end, rate, isLoop));
        }

        /// <summary>
        /// アニメーションクリップを再生させる
        /// </summary>
        /// <param name="name">再生したいアニメーションクリップの名前</param>
        /// <param name="reset">強制的に最初から再生するか</param>
        void Animator2D::Play(const std::string& name, bool reset)
        {
            auto it = m_clips.find(name);
            if (it == m_clips.end())
            {
                return;
            }

            // 違うアニメを再生するときまたは同じアニメでも最初から再生したいとき
            if (reset || m_currentClip != &it->second)
            {
                m_currentClip = &it->second;
                m_currentTime = 0.0f;  // 再生時間をリセット
                m_isPlaying   = true;
            }
            // 再生を再開したいとき
            else if (!m_isPlaying)
            {
                m_isPlaying = true;
            }
        }

        /// <summary>
        /// アニメーションクリップの更新
        /// </summary>
        void Animator2D::Update()
        {
            if (!m_currentClip || !m_pRenderer || !m_isPlaying)
            {
                return;
            }

            // デルタタイムを加算
            m_currentTime += API::Timer().GetDeltaTime();

            // 1周にかかる合計時間を計算
            float duration = static_cast<float>(m_currentClip->GetFrameCount()) / m_currentClip->frameRate;

            // ループ処理
            if (m_currentClip->isLoop)
            {
                // 時間が duration を超えたら、余りをとって巻き戻す
                m_currentTime = std::fmod(m_currentTime, duration);
            }
            else
            {
                // ループなしの場合の終了判定
                // duration を超えていたら終了処理
                if (m_currentTime >= duration)
                {
                    m_isPlaying = false;

                    // 最後のコマの開始時間にセットして止める
                    m_currentTime = static_cast<float>(m_currentClip->GetFrameCount() - 1) / m_currentClip->frameRate;
                }
            }

            // 今表示すべきフレーム番号を取得
            int frameIndex = m_currentClip->GetFrameIndex(m_currentTime);

            // フレームをセット
            m_pRenderer->SetFrame(frameIndex);
        }
    }  // namespace Component
}  // namespace Game