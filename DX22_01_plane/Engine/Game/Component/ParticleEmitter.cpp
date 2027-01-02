//インクルード=================================================
#include "ParticleEmitter.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Game/Object/GameObject.h"
#include "Engine/Utility/RandomGenerator.h"
#include "Engine/Utility/Timer.h"
#include "ParticleSystem.h"
#include "Transform.h"

namespace Game
{
    namespace Component
    {
        namespace
        {
            using Random = Utility::RandomGenerator;

            /// <summary>
            /// 固定値の場合は乱数を消費せずに返す。
            /// </summary>
            /// <param name="range">初期値の抽選範囲</param>
            /// <returns>範囲内の一様乱数。下限が上限以上の場合は下限値</returns>
            float Sample(const Data::FloatRange& range)
            {
                return range.min < range.max ? Random::GetRandomFloat(range.min, range.max) : range.min;
            }

            /// <summary>
            /// 同じ発生点から出す粒子に共通の補正量を求める。
            /// </summary>
            /// <param name="settings">強さの最小時と最大時の補正量を含む発生設定</param>
            /// <param name="strength">発生の強さ。0～1の範囲に制限して使用する。</param>
            /// <returns>強さに応じて線形補間した半径・初速度・寿命の補正量</returns>
            Data::ParticleModifiers CalculateModifiers(const Data::ParticleEmitterSettings& settings, float strength)
            {
                const auto& low  = settings.atMinStrength;
                const auto& high = settings.atMaxStrength;
                const float t    = std::clamp(strength, 0.0f, 1.0f);

                Data::ParticleModifiers modifiers {};
                modifiers.radiusScale    = std::lerp(low.radiusScale, high.radiusScale, t);
                modifiers.velocityScale  = std::lerp(low.velocityScale, high.velocityScale, t);
                modifiers.velocityOffset = Common::Math::Vector3::Lerp(low.velocityOffset, high.velocityOffset, t);
                modifiers.lifetimeOffset = std::lerp(low.lifetimeOffset, high.lifetimeOffset, t);

                return modifiers;
            }

            /// <summary>
            /// 発生面に沿った前方向を求める。方向が未指定のときは法線に垂直な軸を選ぶ。
            /// </summary>
            /// <param name="normal">発生面の正規化済みの法線</param>
            /// <param name="direction">前方向の基準となるワールド座標のベクトル</param>
            /// <returns>発生面に沿った前向きの単位ベクトル</returns>
            Common::Math::Vector3 CalculateForward(const Common::Math::Vector3& normal, const Common::Math::Vector3& direction)
            {
                // 法線方向の成分を取り除き、指定された方向を発生面に投影する。
                auto forward = direction - normal * direction.Dot(normal);
                if (forward.LengthSquared() < 1.0e-12f)
                {
                    // 投影後の長さがほぼゼロなら、法線と平行にならない軸から前方向を作る。
                    const auto axis = std::abs(normal.x) < 0.8f ? Common::Math::Vector3::UnitX : Common::Math::Vector3::UnitZ;
                    forward         = normal.Cross(axis);
                }

                forward.Normalize();
                return forward;
            }

            /// <summary>
            /// 発生点のローカル座標で、形状に応じた位置と射出方向を求める。
            /// </summary>
            /// <param name="settings">発生形状とその寸法を指定する設定</param>
            /// <param name="angle">円周上の配置に使う角度 [rad]</param>
            /// <param name="offset">発生点からの相対位置の出力先。点から発生させる場合は初期値のゼロを使う。</param>
            /// <param name="direction">形状に沿った射出方向の出力先</param>
            void SampleShape(const Data::ParticleEmitterSettings& settings,
                             float angle,
                             Common::Math::Vector3& offset,
                             Common::Math::Vector3& direction)
            {
                // 点とボックスでは、発生面の法線にあたるローカルの上方向を使う。
                direction = Common::Math::Vector3::UnitY;

                switch (settings.shape)
                {
                    case Data::EmissionShape::Point:
                        break;

                    case Data::EmissionShape::Box:
                    {
                        const auto& half = settings.halfExtents;
                        offset           = Common::Math::Vector3(Sample({-half.x, half.x}), Sample({-half.y, half.y}), Sample({-half.z, half.z}));
                        break;
                    }

                    case Data::EmissionShape::Sphere:
                    case Data::EmissionShape::Cone:
                    {
                        const bool sphere   = settings.shape == Data::EmissionShape::Sphere;
                        const float azimuth = Random::GetRandomFloat(0.0f, DirectX::XM_2PI);
                        const Common::Math::Vector3 radial(std::sin(azimuth), 0.0f, std::cos(azimuth));

                        // 射出方向が一様に分布するよう、角度の余弦にあたるY成分を抽選する。
                        const float y = Sample({sphere ? -1.0f : std::cos(settings.coneAngle), 1.0f});
                        direction     = radial * std::sqrt((std::max)(0.0f, 1.0f - y * y)) + Common::Math::Vector3::UnitY * y;

                        // 球の体積、円錐の底面積に対してそれぞれ一様に分布させる。
                        const float u = Random::GetRandomFloat(0.0f, 1.0f);
                        offset        = (sphere ? direction * std::cbrt(u) : radial * std::sqrt(u)) * settings.shapeRadius;
                        break;
                    }

                    case Data::EmissionShape::Ring:
                        direction = Common::Math::Vector3(std::sin(angle), 0.0f, std::cos(angle));
                        offset    = direction * settings.shapeRadius;
                        break;
                }
            }
        }  // namespace

        /// <summary>
        /// 次の固定更新から先頭のバーストを含めて再生する。
        /// </summary>
        void ParticleEmitter::Playback::Play()
        {
            m_playing   = true;
            m_timeLeft  = 0.0f;
            m_remainder = 0.0f;
        }

        /// <summary>
        /// 再生を終了し、残り時間を破棄する。
        /// </summary>
        void ParticleEmitter::Playback::Stop()
        {
            m_playing   = false;
            m_timeLeft  = 0.0f;
            m_remainder = 0.0f;
        }

        /// <summary>
        /// 再生を1ステップ進め、開始時のバーストと経過時間に応じた発生数を返す。
        /// </summary>
        /// <param name="settings">発生頻度、再生時間、バースト数、ループの設定</param>
        /// <returns>今回の固定更新で発生させる粒子数。停止中は0</returns>
        int ParticleEmitter::Playback::Advance(const Data::ParticleEmitterSettings& settings)
        {
            if (!m_playing)
            {
                return 0;
            }

            // 再生開始時とループの先頭で、継続発生分にバースト分を加える。
            int count = 0;
            if (m_timeLeft <= 0.0f)
            {
                count = settings.burstCount;
                m_timeLeft += (std::max)(0.0f, settings.duration);
            }

            if (settings.loop)
            {
                // 周期をまたいでも、固定更新の余り時間と1個に満たない発生量を繰り越す。
                m_timeLeft = (std::max)(m_timeLeft, 0.0f) - Utility::Timer::FIXED_DELTA_TIME;
                return count + Accumulate(settings.emissionRate, m_remainder);
            }

            // 累積個数の差を取ることで、最終ステップが固定刻みより短くても予定数を出し切る。
            const auto emitted = [&settings](float timeLeft)
            {
                return static_cast<int>((settings.duration - timeLeft) * settings.emissionRate);
            };

            const float nextTimeLeft = (std::max)(0.0f, m_timeLeft - Utility::Timer::FIXED_DELTA_TIME);
            count += emitted(nextTimeLeft) - emitted(m_timeLeft);

            m_timeLeft = nextTimeLeft;
            m_playing  = m_timeLeft > 0.0f;

            return count;
        }

        /// <summary>
        /// 連続発生の端数を発生点ごとに保持し、今回の固定更新で出す個数を返す。
        /// </summary>
        /// <param name="rate">1秒あたりの発生数 [個/s]</param>
        /// <param name="remainder">前回から繰り越した発生量。今回の整数分を引いた端数を書き戻す。</param>
        /// <returns>繰り越し分を含めて今回発生させる粒子数</returns>
        int ParticleEmitter::Accumulate(float rate, float& remainder)
        {
            remainder += (std::max)(0.0f, rate) * Utility::Timer::FIXED_DELTA_TIME;
            const int count = static_cast<int>(remainder);
            remainder -= count;

            return count;
        }

        /// <summary>
        /// 発生した粒子を管理するシステムを設定する。
        /// </summary>
        /// <param name="owner">所属するゲームオブジェクト</param>
        /// <param name="system">発生した粒子を追加するシステム</param>
        ParticleEmitter::ParticleEmitter(Game::Object::GameObject& owner, my::observer_ptr<ParticleSystem> system) :
            Component(owner),
            m_pSystem(system)
        {}

        /// <summary>
        /// 自動再生の設定を差し替える。発生済みの粒子には影響しない。
        /// </summary>
        /// <param name="effect">次の自動再生に使うエフェクト。nullptrで設定を解除する。</param>
        void ParticleEmitter::SetEffect(std::shared_ptr<const Data::ParticleEffect> effect)
        {
            Stop();
            m_effect = std::move(effect);
        }

        /// <summary>
        /// 所有者の位置からの自動再生を開始する。
        /// </summary>
        void ParticleEmitter::Play()
        {
            if (m_effect)
            {
                m_playback.Play();
            }
        }

        /// <summary>
        /// 発生済みの粒子を残して自動再生を停止する。
        /// </summary>
        void ParticleEmitter::Stop()
        {
            m_playback.Stop();
        }

        /// <summary>
        /// 無効化前の再生を持ち越さない。
        /// </summary>
        void ParticleEmitter::OnDisable()
        {
            Stop();
        }

        /// <summary>
        /// 自動再生中は所有者の位置・姿勢に追従して発生させる。
        /// </summary>
        void ParticleEmitter::FixedUpdate()
        {
            if (!IsPlaying())
            {
                return;
            }

            const int count = m_playback.Advance(m_effect->emitter);
            if (count <= 0)
            {
                return;
            }

            // 自動再生では、発生する瞬間の所有者の位置と姿勢を使う。
            if (const auto transform = m_owner->GetTransform())
            {
                Emit(m_effect, {transform->GetPosition(), transform->GetUp(), transform->GetForward()}, count);
            }
        }

        /// <summary>
        /// 発生点の座標系で初期値を決め、ワールド座標に変換して粒子を追加する。
        /// </summary>
        /// <param name="effect">発生させるエフェクト</param>
        /// <param name="spawn">発生点の位置・姿勢と初期値の補正に使う強さ</param>
        /// <param name="count">今回発生させる個数</param>
        void ParticleEmitter::Emit(const std::shared_ptr<const Data::ParticleEffect>& effect, const Data::ParticleSpawn& spawn, int count)
        {
            if (!effect || count <= 0 || !IsActiveInHierarchy() || !m_pSystem || !m_pSystem->CanAddParticle())
            {
                return;
            }

            const auto& settings = effect->emitter;
            const auto modifiers = CalculateModifiers(settings, spawn.strength);

            // 法線の長さがほぼゼロなら、水平面を基準にする。
            auto normal = spawn.normal;
            if (normal.LengthSquared() < 1.0e-6f)
            {
                normal = Common::Math::Vector3::UnitY;
            }
            normal.Normalize();

            const auto forward = CalculateForward(normal, spawn.direction);
            const auto side    = normal.Cross(forward);

            // 発生点の横・法線・前方向を基準に、位置のずれと速度をワールド座標に変換する。
            const auto toWorld = [&](const Common::Math::Vector3& value)
            {
                return side * value.x + normal * value.y + forward * value.z;
            };

            // 円周上では開始角だけを抽選し、一度に出す粒子を等間隔に配置する。
            const float rotation = settings.shape == Data::EmissionShape::Ring ? Random::GetRandomFloat(0.0f, DirectX::XM_2PI) : 0.0f;

            for (int i = 0; i < count && m_pSystem->CanAddParticle(); ++i)
            {
                Common::Math::Vector3 offset;
                Common::Math::Vector3 direction;
                SampleShape(settings, rotation + i * (DirectX::XM_2PI / count), offset, direction);

                Data::Particle particle {};
                particle.effect     = effect;
                particle.baseRadius = Sample(settings.radius) * modifiers.radiusScale;

                // 発生面に粒子が埋まりにくいように、中心を法線方向へ半径分だけ移す。
                if (settings.offsetByRadius)
                {
                    offset.y += particle.baseRadius;
                }
                particle.position = spawn.position + toWorld(offset);

                // 各軸の初速度に射出速度と補正量を加えてから、全体に倍率を掛ける。
                const Common::Math::Vector3 velocity {Sample(settings.velocityX), Sample(settings.velocityY), Sample(settings.velocityZ)};
                particle.velocity = toWorld(velocity + direction * Sample(settings.speed) + modifiers.velocityOffset) * modifiers.velocityScale;

                particle.lifetime = Sample(settings.lifetime) + modifiers.lifetimeOffset;
                particle.rotation = Sample(settings.rotation);

                m_pSystem->AddParticle(std::move(particle));
            }
        }
    }  // namespace Component
}  // namespace Game
