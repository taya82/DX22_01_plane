#pragma once

#include <cstddef>
#include <span>
#include <vector>

#include "Component.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/Data/Particle.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 発生元や描画方法にかかわらず、粒子の状態を寿命まで管理する。
        /// </summary>
        class ParticleSystem : public Component
        {
            TYPE_INFO(ParticleSystem, &Component::s_typeInfo);

        public:
            explicit ParticleSystem(Game::Object::GameObject& owner, std::size_t capacity = 256);

            void FixedUpdate() override;
            void AddParticle(Data::Particle particle);

            /// <summary>
            /// 新しい粒子を受け入れられるかどうかを判定する。
            /// </summary>
            /// <returns>システムが有効で、粒子数が上限に達していない場合はtrue</returns>
            [[nodiscard]] bool CanAddParticle() const
            {
                return IsActiveInHierarchy() && m_particles.size() < m_capacity;
            }

        public:
            // --- ゲッター ---

            /// <summary>
            /// 現在保持している粒子を発生順に取得する。
            /// </summary>
            /// <returns>生存中の粒子を参照する読み取り専用の範囲</returns>
            [[nodiscard]] std::span<const Data::Particle> GetParticles() const
            {
                return m_particles;
            }

        protected:
            void OnDisable() override;

        private:
            const std::size_t m_capacity;
            std::vector<Data::Particle> m_particles;
        };
    }  // namespace Component
}  // namespace Game
