#pragma once

#include <SimpleMath.h>
#include <string>

namespace Game
{
    namespace Data
    {
        /// <summary>
        /// 粒子の初期値を抽選する範囲。上下限を揃えると固定値になる。
        /// </summary>
        struct FloatRange
        {
            float min = 0.0f;
            float max = 0.0f;
        };

        /// <summary>
        /// 粒子の発生位置と射出方向を決める形状
        /// </summary>
        enum class EmissionShape
        {
            Point,   // 発生点から法線方向に射出する。
            Sphere,  // 球の内部に一様に分布させ、中心から外側へ射出する。
            Box,     // 直方体の内部に一様に分布させ、法線方向に射出する。
            Cone,    // 円形の底面から、法線を軸とする円錐の範囲内に射出する。
            Ring     // 円周上に等間隔に配置し、発生面に沿って放射状に射出する。
        };

        /// <summary>
        /// 発生時の強さに応じて、抽選した初期値に適用する補正量
        /// </summary>
        struct ParticleModifiers
        {
            float radiusScale   = 1.0f;
            float velocityScale = 1.0f;
            DirectX::SimpleMath::Vector3 velocityOffset;  // ローカル座標 [m/s]
            float lifetimeOffset = 0.0f;                  // [s]
        };

        /// <summary>
        /// 発生の間隔・形状と、発生時に粒子ごとに決める値の範囲
        /// </summary>
        struct ParticleEmitterSettings
        {
            float emissionRate = 0.0f;  // 継続して発生させる個数 [個/s]
            float duration     = 1.0f;  // 1回の再生時間 [s]
            int burstCount     = 0;     // 再生開始時にまとめて発生させる個数
            bool loop          = false;

            EmissionShape shape = EmissionShape::Point;
            float shapeRadius   = 0.0f;                // 球・円錐の底面・円周の半径 [m]
            float coneAngle     = 0.0f;                // 円錐の半頂角 [rad]
            DirectX::SimpleMath::Vector3 halfExtents;  // ボックスの各軸の半幅 [m]
            bool offsetByRadius = false;               // 粒子の半径だけ発生面から離す

            // 発生点のローカル座標系。Xは横方向、Yは法線方向、Zは前方向。
            FloatRange velocityX;
            FloatRange velocityY;
            FloatRange velocityZ;
            FloatRange speed;  // 発生形状に沿って加える速さ [m/s]
            FloatRange radius {1.0f, 1.0f};
            FloatRange lifetime {1.0f, 1.0f};
            FloatRange rotation;  // [rad]

            // 発生点から渡された強さに応じて、2つの補正量を線形補間する。
            ParticleModifiers atMinStrength;
            ParticleModifiers atMaxStrength;
        };

        /// <summary>
        /// 発生後の運動と、寿命に応じた半径・色・不透明度の変化
        /// </summary>
        struct ParticleSimulationSettings
        {
            DirectX::SimpleMath::Vector3 gravity;  // [m/s²]
            float drag          = 0.0f;            // 速度の減衰率 [1/s]
            float endScale      = 1.0f;            // 寿命に達したときの半径の倍率
            float initialRadius = 0.0f;            // 膨張開始時の半径 [m]
            float expansionTime = 0.0f;            // 発生直後に膨張する時間 [s]
            DirectX::SimpleMath::Color startColor {1.0f, 1.0f, 1.0f, 1.0f};
            DirectX::SimpleMath::Color endColor {1.0f, 1.0f, 1.0f, 1.0f};
            float fadeIn  = 0.0f;  // 寿命に占めるフェードインの割合
            float fadeOut = 0.0f;  // 寿命に占めるフェードアウトの割合
        };

        /// <summary>
        /// 粒子の色と描画済みの色を合成する方法
        /// </summary>
        enum class ParticleBlend
        {
            Alpha,       // 粒子の不透明度に応じて2色を混ぜる。
            Additive,    // 描画済みの色に粒子の色を加える。
            Subtractive  // 描画済みの色から粒子の色を引く。
        };

        /// <summary>
        /// 描画に使うアセットのパスと合成方法。GPUリソースは描画側で管理する。
        /// </summary>
        struct ParticleRenderSettings
        {
            std::string texture;
            std::string vertexShader = "Assets/Shader/VS/VS_Particle.hlsl";
            std::string pixelShader  = "Assets/Shader/PS/PS_UnlitTexture.hlsl";
            ParticleBlend blend      = ParticleBlend::Alpha;

            bool operator==(const ParticleRenderSettings&) const = default;
        };

        /// <summary>
        /// 1種類のエフェクトを定義する設定。再生中の状態は含めない。
        /// </summary>
        struct ParticleEffect
        {
            ParticleEmitterSettings emitter;
            ParticleSimulationSettings simulation;
            ParticleRenderSettings render;
        };
    }  // namespace Data
}  // namespace Game
