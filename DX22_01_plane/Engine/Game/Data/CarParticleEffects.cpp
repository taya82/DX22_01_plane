//インクルード=================================================
#include "CarParticleEffects.h"

#include <algorithm>

#include "Engine/Common/Math/MathTypes.h"

namespace Game
{
    namespace Data
    {
        namespace
        {
            /// <summary>
            /// 走行・発進・着地で共通の砂煙の設定を作成する。
            /// </summary>
            /// <returns>砂煙の色、減衰、描画アセットを指定した共通設定</returns>
            ParticleEffect CreateSandDust()
            {
                ParticleEffect effect {};
                effect.emitter.rotation      = {-DirectX::XM_PI, DirectX::XM_PI};
                effect.simulation.drag       = 0.8f;
                effect.simulation.endScale   = 3.4f;
                effect.simulation.startColor = Common::Math::Color(0.87f, 0.73f, 0.53f, 0.62f);
                effect.simulation.endColor   = effect.simulation.startColor;
                effect.simulation.fadeOut    = 1.0f;
                effect.render.texture        = "Assets/Texture/SandDust.png";
                effect.render.vertexShader   = "Assets/Shader/VS/VS_SandDust.hlsl";
                return effect;
            }

            /// <summary>
            /// 走行中は車速で決まる半径と速度にばらつきを加え、徐々に濃くする。
            /// </summary>
            /// <returns>車速に応じて粒径や初速度、寿命が変わる走行時の砂煙の設定</returns>
            ParticleEffect CreateDrivingDust()
            {
                auto effect                          = CreateSandDust();
                auto& emitter                        = effect.emitter;
                emitter.shape                        = EmissionShape::Box;
                emitter.halfExtents.x                = 0.14f;
                emitter.offsetByRadius               = true;
                emitter.emissionRate                 = 48.0f;
                emitter.velocityX                    = {-0.65f, 0.65f};
                emitter.radius                       = {0.8f, 1.2f};
                emitter.lifetime                     = {0.40f, 0.55f};
                emitter.atMinStrength.radiusScale    = 0.14f;
                emitter.atMinStrength.velocityOffset = Common::Math::Vector3(0.0f, 0.45f, -0.5f);
                emitter.atMaxStrength.radiusScale    = 1.12f;
                emitter.atMaxStrength.velocityOffset = Common::Math::Vector3(0.0f, 1.35f, -2.3f);
                emitter.atMaxStrength.lifetimeOffset = 0.74f;
                effect.simulation.fadeIn             = 1.0f / 12.0f;
                return effect;
            }

            /// <summary>
            /// 発進・着地では接地点の小さな粒から素早く砂煙を広げる。
            /// </summary>
            /// <returns>接地点から短時間で膨らむ発進・着地用の砂煙の共通設定</returns>
            ParticleEffect CreateBurstDust()
            {
                auto effect                     = CreateSandDust();
                effect.simulation.initialRadius = 0.10f;
                effect.simulation.expansionTime = 0.12f;
                return effect;
            }

            /// <summary>
            /// 急発進時は各輪から駆動方向の後ろへ一気に弾き、その後も砂煙を残す。
            /// </summary>
            /// <returns>急発進直後の噴き上げと、その後の継続発生を指定した砂煙の設定</returns>
            ParticleEffect CreateLaunchDust()
            {
                auto effect           = CreateBurstDust();
                auto& emitter         = effect.emitter;
                emitter.shape         = EmissionShape::Box;
                emitter.halfExtents.x = 0.35f;
                emitter.burstCount    = 24;
                emitter.duration      = 1.5f;
                emitter.emissionRate  = 32.0f / emitter.duration;
                emitter.velocityX     = {-6.0f, 6.0f};
                emitter.velocityY     = {2.5f, 7.0f};
                emitter.velocityZ     = {-14.0f, -6.0f};
                emitter.radius        = {0.85f, 1.65f};
                emitter.lifetime      = {1.25f, 1.85f};
                return effect;
            }

            /// <summary>
            /// 着地時は路面に沿って放射状に弾き、立ち上がる高さにばらつきを加える。
            /// </summary>
            /// <returns>着地の強さに応じて放射状に広がる砂煙の設定</returns>
            ParticleEffect CreateLandingDust()
            {
                auto effect                         = CreateBurstDust();
                auto& emitter                       = effect.emitter;
                emitter.shape                       = EmissionShape::Ring;
                emitter.burstCount                  = 10;
                emitter.duration                    = 0.0f;
                emitter.speed                       = {7.5f, 11.0f};
                emitter.velocityY                   = {1.8f, 3.8f};
                emitter.radius                      = {0.48f, 0.78f};
                emitter.lifetime                    = {0.70f, 0.95f};
                emitter.atMaxStrength.radiusScale   = 1.65f;
                emitter.atMaxStrength.velocityScale = 1.65f;
                return effect;
            }
        }  // namespace

        /// <summary>
        /// 複数のエフェクトで同じアセットを重複して準備しないように描画設定をまとめる。
        /// </summary>
        /// <returns>設定済みのエフェクトから重複を除いた描画設定の一覧</returns>
        std::vector<ParticleRenderSettings> CarParticleEffects::GetRenderSettings() const
        {
            std::vector<ParticleRenderSettings> settings;
            for (const auto& effect : {driving, launch, landing})
            {
                if (effect && std::ranges::find(settings, effect->render) == settings.end())
                {
                    settings.emplace_back(effect->render);
                }
            }
            return settings;
        }

        /// <summary>
        /// アセットの事前読み込みと車両の初期化で同じ設定を参照する。
        /// </summary>
        /// <returns>走行・急発進・着地で使う既定のエフェクト一式への参照</returns>
        const CarParticleEffects& GetCarParticleEffects()
        {
            static const CarParticleEffects effects {
                std::make_shared<const ParticleEffect>(CreateDrivingDust()),
                std::make_shared<const ParticleEffect>(CreateLaunchDust()),
                std::make_shared<const ParticleEffect>(CreateLandingDust()),
            };
            return effects;
        }
    }  // namespace Data
}  // namespace Game
