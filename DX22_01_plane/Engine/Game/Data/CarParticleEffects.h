#pragma once

#include <memory>
#include <vector>

#include "ParticleEffect.h"

namespace Game
{
    namespace Data
    {
        /// <summary>
        /// 車両の接地状態に応じて使い分けるエフェクト
        /// </summary>
        struct CarParticleEffects
        {
            std::shared_ptr<const ParticleEffect> driving;
            std::shared_ptr<const ParticleEffect> launch;
            std::shared_ptr<const ParticleEffect> landing;

            /// <summary>
            /// 車両の演出に必要なエフェクトが揃っているかどうかを判定する。
            /// </summary>
            /// <returns>走行・急発進・着地のすべてにエフェクトが設定されている場合はtrue</returns>
            [[nodiscard]] bool IsValid() const
            {
                return driving && launch && landing;
            }

            [[nodiscard]] std::vector<ParticleRenderSettings> GetRenderSettings() const;
        };

        [[nodiscard]] const CarParticleEffects& GetCarParticleEffects();
    }  // namespace Data
}  // namespace Game
