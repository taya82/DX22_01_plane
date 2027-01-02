#pragma once

#include <memory>
#include <my/observer_ptr.h>

#include "Component.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/Data/Particle.h"
#include "Engine/Game/Data/ParticleEffect.h"

namespace Game
{
    namespace Component
    {
        class ParticleSystem;

        /// <summary>
        /// 設定に従って粒子を生成する。所有者の位置での自動再生と、発生点を指定した手動発生に対応する。
        /// </summary>
        class ParticleEmitter : public Component
        {
            TYPE_INFO(ParticleEmitter, &Component::s_typeInfo);

        public:
            /// <summary>
            /// 1回の再生の進行状態。同じタイミングで複数の発生点から出す場合は、発生数を共有できる。
            /// </summary>
            class Playback
            {
            public:
                void Play();
                void Stop();
                [[nodiscard]] int Advance(const Data::ParticleEmitterSettings& settings);

                /// <summary>
                /// 発生数の計算を続けるかどうかを判定する。
                /// </summary>
                /// <returns>再生開始から停止または再生終了までの間はtrue</returns>
                [[nodiscard]] bool IsPlaying() const
                {
                    return m_playing;
                }

            private:
                bool m_playing    = false;
                float m_timeLeft  = 0.0f;
                float m_remainder = 0.0f;
            };

        public:
            ParticleEmitter(Game::Object::GameObject& owner, my::observer_ptr<ParticleSystem> system);

            void FixedUpdate() override;
            void Play();
            void Stop();
            void Emit(const std::shared_ptr<const Data::ParticleEffect>& effect, const Data::ParticleSpawn& spawn, int count);
            [[nodiscard]] static int Accumulate(float rate, float& remainder);

        public:
            // --- ゲッター ---

            /// <summary>
            /// 自動再生に使用するエフェクトを取得する。
            /// </summary>
            /// <returns>現在のエフェクトの設定。未設定の場合はnullptr</returns>
            [[nodiscard]] const std::shared_ptr<const Data::ParticleEffect>& GetEffect() const
            {
                return m_effect;
            }

            /// <summary>
            /// 所有者の位置で自動再生しているかどうかを判定する。
            /// </summary>
            /// <returns>自動再生中はtrue。手動での発生は含まない。</returns>
            [[nodiscard]] bool IsPlaying() const
            {
                return m_playback.IsPlaying();
            }

        public:
            // --- セッター ---

            void SetEffect(std::shared_ptr<const Data::ParticleEffect> effect);

        protected:
            void OnDisable() override;

        private:
            const my::observer_ptr<ParticleSystem> m_pSystem;
            std::shared_ptr<const Data::ParticleEffect> m_effect;
            Playback m_playback;
        };
    }  // namespace Component
}  // namespace Game
