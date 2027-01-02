#pragma once

#include <SimpleMath.h>
#include <memory>

namespace Game
{
    namespace Data
    {
        struct ParticleEffect;

        /// <summary>
        /// ワールド座標で更新する粒子。設定を差し替えても発生時の設定を寿命まで参照する。
        /// </summary>
        struct Particle
        {
            std::shared_ptr<const ParticleEffect> effect;
            DirectX::SimpleMath::Vector3 position;
            DirectX::SimpleMath::Vector3 velocity;
            float age        = 0.0f;
            float lifetime   = 0.0f;
            float baseRadius = 0.0f;
            float rotation   = 0.0f;

            // 現在の描画に使う値
            float radius = 0.0f;
            DirectX::SimpleMath::Color color;
        };

        /// <summary>
        /// 発生ごとに指定するワールド座標の位置・姿勢と、エフェクトの強さ
        /// </summary>
        struct ParticleSpawn
        {
            DirectX::SimpleMath::Vector3 position;
            DirectX::SimpleMath::Vector3 normal    = DirectX::SimpleMath::Vector3::UnitY;
            DirectX::SimpleMath::Vector3 direction = DirectX::SimpleMath::Vector3::UnitZ;
            float strength                         = 0.0f;  // [0, 1]
        };
    }  // namespace Data
}  // namespace Game
