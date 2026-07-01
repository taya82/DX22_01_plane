#pragma once

#include <my/observer_ptr.h>
#include <my/type_info.h>
#include <unordered_map>

#include "AnimationClip.h"
#include "Component.h"

namespace Game
{
    namespace Component
    {
        class SpriteRenderer;

        /// <summary>
        /// <para>スプライトシートのアニメーションを行うコンポーネント</para>
        /// <para>アニメーションクリップを登録できる</para>
        /// </summary>
        class Animator2D : public Component
        {
        private:
            using ClipMap = std::unordered_map<std::string, AnimationClip>;

        private:
            ClipMap m_clips;                                // 登録されたすべてのアニメーションクリップを保持する
            my::observer_ptr<AnimationClip> m_currentClip;  // 現在再生中のクリップを指す
            float m_currentTime;                            // 現在のアニメーション再生時間
            bool m_isPlaying;                               // 現在アニメーションが再生中かどうか

            // アニメーションを再生するスプライトレンダラーへのポインタ
            my::observer_ptr<SpriteRenderer> m_pRenderer;

        public:
            // クラスごとの型情報
            static inline const my::type_info s_typeInfo {&Component::s_typeInfo};

        public:
            Animator2D();

            void Initialize() override;

            void AddClip(const AnimationClip& clip);
            void AddClip(const std::string& name, int start, int end, float rate, bool isLoop);

            void Play(const std::string& name, bool reset = true);
            void Update() override;

            /// <summary>
            /// アニメーションの再生を停止する
            /// </summary>
            void StopAnimation()
            {
                m_isPlaying = false;
            }

            /// <summary>
            /// アニメーションが再生中かどうかを返す
            /// </summary>
            /// <returns>再生中であればtrue、そうでなければfalse</returns>
            [[nodiscard]] bool IsPlaying() const
            {
                return m_isPlaying;
            }

            /// <summary>
            /// アニメーションが最後まで再生し終えたかどうかを返す
            /// </summary>
            /// <returns>最後まで再生し終えたかどうか</returns>
            [[nodiscard]] bool IsFinished() const
            {
                return m_currentClip ? m_currentClip->IsFinishedClip(m_currentTime) : true;
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] auto typeInfo() const -> const my::type_info& override
            {
                return Animator2D::s_typeInfo;
            }
        };
    }  // namespace Component
}  // namespace Game