//インクルード=================================================
#include "ParticleSystem.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Game/Data/ParticleEffect.h"
#include "Engine/Utility/Timer.h"

namespace Game
{
    namespace Component
    {
        namespace
        {
            /// <summary>
            /// 発生直後と固定更新後に、現在の経過時間から半径と色を求める。
            /// </summary>
            /// <param name="particle">経過時間をもとに半径と色を更新する粒子</param>
            void UpdateAppearance(Data::Particle& particle)
            {
                const auto& settings = particle.effect->simulation;
                const float age      = particle.age / particle.lifetime;
                particle.radius      = particle.baseRadius * std::lerp(1.0f, settings.endScale, age);
                if (particle.age < settings.expansionTime)
                {
                    particle.radius = std::lerp(settings.initialRadius, particle.radius, particle.age / settings.expansionTime);
                }

                particle.color = Common::Math::Color::Lerp(settings.startColor, settings.endColor, age);
                if (age < settings.fadeIn)
                {
                    particle.color.w *= age / settings.fadeIn;
                }
                if (1.0f - age < settings.fadeOut)
                {
                    const float fade = (1.0f - age) / settings.fadeOut;
                    particle.color.w *= fade * fade;
                }
            }
        }  // namespace

        /// <summary>
        /// 粒子の追加時に再確保しないように保存領域を用意する。
        /// </summary>
        /// <param name="owner">所属するゲームオブジェクト</param>
        /// <param name="capacity">同時に保持する粒子の上限</param>
        ParticleSystem::ParticleSystem(Game::Object::GameObject& owner, std::size_t capacity) :
            Component(owner),
            m_capacity(capacity)
        {
            m_particles.reserve(m_capacity);
        }

        /// <summary>
        /// 発生した固定ステップから描画できるように初期状態を設定する。
        /// </summary>
        /// <param name="particle">発生時の位置・速度・寿命とエフェクトの設定を持つ粒子</param>
        void ParticleSystem::AddParticle(Data::Particle particle)
        {
            if (!CanAddParticle() || !particle.effect || particle.lifetime <= 0.0f)
            {
                return;
            }

            UpdateAppearance(particle);
            m_particles.emplace_back(std::move(particle));
        }

        /// <summary>
        /// 粒子を移動し、寿命を迎えた粒子を発生順を保ったまま取り除く。
        /// </summary>
        void ParticleSystem::FixedUpdate()
        {
            constexpr float DT = Utility::Timer::FIXED_DELTA_TIME;
            for (auto& particle : m_particles)
            {
                const auto& settings = particle.effect->simulation;
                particle.age += DT;
                particle.position += particle.velocity * DT;
                particle.velocity += settings.gravity * DT;
                particle.velocity *= (std::max)(0.0f, 1.0f - settings.drag * DT);
                if (particle.age < particle.lifetime)
                {
                    UpdateAppearance(particle);
                }
            }

            std::erase_if(m_particles,
                          [](const Data::Particle& particle)
                          {
                              return particle.age >= particle.lifetime;
                          });
        }

        /// <summary>
        /// 再開時に以前の粒子が表示されないようにする。
        /// </summary>
        void ParticleSystem::OnDisable()
        {
            m_particles.clear();
        }
    }  // namespace Component
}  // namespace Game
