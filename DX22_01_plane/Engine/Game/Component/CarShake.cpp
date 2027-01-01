//インクルード=================================================
#include "CarShake.h"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "Engine/Game/Math/CameraShake.h"
#include "Engine/Game/Math/SmoothFollow.h"
#include "Engine/Game/Object/Car.h"
#include "Engine/Game/State/CarDriveTypes.h"
#include "Rigidbody.h"
#include "Transform.h"
#include "Wheel.h"

// API
#include "Engine/API/TimerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        namespace
        {
            constexpr float IMPACT_DURATION = 0.30f;  // 衝撃から余震が収まるまでの時間 [秒]

            /// <summary>
            /// 停車中や細かな凹凸による振動を除き、加速度に応じた揺れの強さを求める
            /// </summary>
            /// <param name="acceleration">平滑化した車体の加速度 [m/s²]</param>
            /// <param name="gain">加速度あたりの揺れの強さ [1/(m/s²)]</param>
            /// <returns>方向を含む揺れの強さ（-1～1）</returns>
            float CalculateSway(float acceleration, float gain)
            {
                constexpr float DEAD_ZONE = 0.6f;
                const float magnitude     = (std::max)(0.0f, std::abs(acceleration) - DEAD_ZONE);
                return std::copysign((std::min)(magnitude * gain, 1.0f), acceleration);
            }
        }  // namespace

        /// <summary>
        /// 車体の速度と駆動状態を参照するため、所有者とその剛体を取得する。
        /// </summary>
        void CarShake::OnAwake()
        {
            if (m_owner->GetTypeInfo().is_derived_from(Game::Object::Car::s_typeInfo))
            {
                m_pCar       = static_cast<const Game::Object::Car*>(m_owner.get());
                m_pRigidbody = m_owner->FindComponent<Rigidbody>();
            }
        }

        /// <summary>
        /// 無効化時に揺れをリセットする。
        /// </summary>
        void CarShake::OnDisable()
        {
            ResetShake();
        }

        /// <summary>
        /// 物理ステップごとの速度変化から、旋回・起伏による揺れと瞬間的な衝撃を分けて更新する
        /// </summary>
        void CarShake::FixedUpdate()
        {
            if (!CanUpdate())
            {
                ResetShake();
                return;
            }

            // 車輪の横速度補正前に速度を記録する。操作開始前も速度履歴は更新する。
            UpdateMotion();
            if (!m_motion || !m_pCar->AreControlsEnabled())
            {
                ResetOffsets();
                return;
            }

            constexpr float dt = Utility::Timer::FIXED_DELTA_TIME;
            const auto& motion = *m_motion;
            const auto& change = motion.velocityChange;

            // 通常の制動より十分大きな前後・左右の速度変化だけを衝撃として扱う。着地の上下動は含めない。
            constexpr float IMPACT_START = 2.0f;          // 1ステップで衝撃とみなす速度変化 [m/s]
            constexpr float IMPACT_FULL  = 12.0f;         // 衝撃の強さが最大になる速度変化 [m/s]
            constexpr float SPEED_START  = 10.0f / 3.6f;  // 衝撃を感じ始める車速 [m/s]
            constexpr float SPEED_FULL   = 150.0f / 3.6f;
            const float planarChange     = std::hypot(change.x, change.z);
            m_sway.impactRemaining       = (std::max)(0.0f, m_sway.impactRemaining - dt);
            if (planarChange > IMPACT_START && motion.previousPlanarSpeed > SPEED_START)
            {
                // 高速でかすったときは弱くし、連続した接触ではより強い衝撃だけを採用する。
                const float speedRatio  = std::clamp((motion.previousPlanarSpeed - SPEED_START) / (SPEED_FULL - SPEED_START), 0.0f, 1.0f);
                const float changeRatio = std::clamp((planarChange - IMPACT_START) / (IMPACT_FULL - IMPACT_START), 0.0f, 1.0f);
                const float amplitude   = speedRatio * changeRatio;
                if (m_sway.impactRemaining == 0.0f || amplitude > m_sway.impact.Length())
                {
                    // 側面衝突はぶつかった側へ、正面衝突は上へ振る。
                    const DSMath::Vector2 direction(-change.x / planarChange, -change.z / planarChange);
                    m_sway.impact          = direction * amplitude;
                    m_sway.impactRemaining = IMPACT_DURATION;
                }
            }

            // 前後の加減速は使わない。旋回方向に寄せ、車体が上に押し上げられたときは下へ沈める。
            constexpr float ACCEL_RESPONSE = 18.0f;  // 路面の細かな振動を抑える応答係数 [1/s]
            constexpr float SWAY_RESPONSE  = 14.0f;  // 目標位置へ追従する応答係数 [1/s]
            const float lateral            = planarChange > IMPACT_START ? 0.0f : change.x / dt;
            const DSMath::Vector2 acceleration(lateral, change.y / dt);
            m_sway.acceleration = DSMath::Vector2::Lerp(m_sway.acceleration, acceleration, 1.0f - std::exp(-ACCEL_RESPONSE * dt));

            constexpr float LATERAL_GAIN  = 0.65f / 7.0f;
            constexpr float VERTICAL_GAIN = 0.35f / 7.0f;
            const DSMath::Vector2 target(CalculateSway(m_sway.acceleration.x, LATERAL_GAIN), -CalculateSway(m_sway.acceleration.y, VERTICAL_GAIN));
            m_sway.offset = DSMath::Vector2::Lerp(m_sway.offset, target, 1.0f - std::exp(-SWAY_RESPONSE * dt));
        }

        /// <summary>
        /// カメラとメーターが参照する前に、発進時の揺れを描画フレームごとに一度だけ更新する。
        /// </summary>
        void CarShake::Update()
        {
            if (!CanUpdate())
            {
                ResetShake();
                return;
            }
            if (!m_motion || !m_pCar->AreControlsEnabled())
            {
                ResetOffsets();
                return;
            }
            UpdateLaunchShake(API::Timer().GetDeltaTime());
        }

        /// <summary>
        /// 再配置による速度変化を衝撃として扱わないようにする。
        /// </summary>
        void CarShake::OnVehicleReset()
        {
            ResetShake();
        }

        /// <summary>
        /// 再配置や無効化をまたいで速度差を取らないよう、移動履歴と揺れを破棄する。
        /// </summary>
        void CarShake::ResetShake()
        {
            m_previousVelocity.reset();
            m_motion.reset();
            ResetOffsets();
        }

        /// <summary>
        /// 衝撃直後を最大として、揺り戻しを徐々に減衰させる。
        /// </summary>
        /// <returns>衝撃と余震による変位</returns>
        DSMath::Vector2 CarShake::CalculateImpactShake() const
        {
            if (m_sway.impactRemaining <= 0.0f)
            {
                return DSMath::Vector2::Zero;
            }

            const float remaining = m_sway.impactRemaining / IMPACT_DURATION;
            const float phase     = (1.0f - remaining) * 3.0f * std::numbers::pi_v<float>;
            const float wave      = remaining * remaining * remaining * std::cos(phase);
            return m_sway.impact * wave;
        }

        /// <summary>
        /// 更新可能かどうかを判定する。
        /// </summary>
        /// <returns>更新可能であればtrue、そうでなければfalse</returns>
        bool CarShake::CanUpdate() const
        {
            return m_pCar && m_pCar->GetTransform() && m_pRigidbody && m_pRigidbody->IsActiveInHierarchy();
        }

        /// <summary>
        /// 揺れのオフセットをリセットする。
        /// </summary>
        void CarShake::ResetOffsets()
        {
            m_launchShake = {};
            m_sway        = {};
        }

        /// <summary>
        /// 旋回中も進行方向の変化を拾うため、ワールド座標で速度差を求めてから車体基準に変換する
        /// </summary>
        void CarShake::UpdateMotion()
        {
            const auto velocity = m_pRigidbody->GetVelocity();
            if (!std::isfinite(velocity.LengthSquared()))
            {
                ResetShake();
                return;
            }

            if (m_previousVelocity)
            {
                auto inverse = m_pCar->GetTransform()->GetRotationQuaternion();
                inverse.Conjugate();
                const auto previous = DSMath::Vector3::Transform(*m_previousVelocity, inverse);
                const auto change   = DSMath::Vector3::Transform(velocity - *m_previousVelocity, inverse);
                if (!std::isfinite(change.LengthSquared()) || !std::isfinite(previous.LengthSquared()))
                {
                    ResetShake();
                    return;
                }
                m_motion = Motion {change, std::hypot(previous.x, previous.z)};
            }
            m_previousVelocity = velocity;
        }

        /// <summary>
        /// 車速と接地輪の空転から、カメラとメーターで共通の発進・再加速時の揺れを求める
        /// </summary>
        /// <param name="dt">前フレームからの経過時間 [秒]</param>
        void CarShake::UpdateLaunchShake(float dt)
        {
            constexpr float RESET_FRAME_TIME = 0.25f;   // 速度の履歴を破棄するフレーム間隔 [秒]
            constexpr float SPEED_RESPONSE   = 8.0f;    // 発進判定用の応答係数。画角の調整とは独立させる [1/s]
            constexpr float FADE_START_KMH   = 40.0f;   // 車速に応じて揺れを弱め始める速度 [km/h]
            constexpr float MAX_SPEED_KMH    = 110.0f;  // 新たな揺れを加えなくなる速度 [km/h]
            constexpr float START_ACCEL      = 1.0f;    // 揺れ始める加速度 [m/s²]
            constexpr float FULL_ACCEL       = 6.0f;    // 揺れが最大になる加速度 [m/s²]
            constexpr float REACCEL_SHAKE    = 0.65f;   // アクセルを踏み直した瞬間の揺れの強さ（0～1）
            constexpr float FULL_SLIP        = 4.0f;    // 空転による揺れが最大になる前後スリップ速度 [m/s]
            constexpr float RISE_RESPONSE    = 18.0f;   // 加速に合わせて揺れを強める速さ [1/s]
            constexpr float DECAY_RESPONSE   = 3.0f;    // 揺れが収まる速さ [1/s]

            auto& shake = m_launchShake;
            if (!std::isfinite(dt) || dt <= 0.0f)
            {
                shake = {};
                return;
            }

            const auto velocity = m_pRigidbody->GetVelocity();
            if (!std::isfinite(velocity.LengthSquared()))
            {
                shake = {};
                return;
            }

            // 走行中の復帰や長いフレームをまたいだ速度差は急加速に含めない。
            const float groundSpeed   = std::hypot(velocity.x, velocity.z);
            const bool drivingForward = m_pCar->GetDriveState() == State::DriveState::Forward;
            if (!shake.initialized || dt > RESET_FRAME_TIME)
            {
                shake                   = {};
                shake.groundSpeed       = groundSpeed;
                shake.wasDrivingForward = drivingForward;
                shake.initialized       = true;
                return;
            }

            // 加速度には上下動を含めず、速度による減衰にはメーターと同じ車体基準の平面速度を使う。
            Math::SmoothFollow(groundSpeed, SPEED_RESPONSE, dt, shake.groundSpeed, shake.acceleration);
            const bool canShake  = drivingForward && (!shake.wasDrivingForward || shake.acceleration > START_ACCEL);
            const float speedKmh = canShake ? m_pCar->CalculatePlanarSpeedMps() * 3.6f : 0.0f;
            float target         = 0.0f;
            if (canShake && speedKmh < MAX_SPEED_KMH && m_pCar->CountGroundedWheels() > 0)
            {
                const float speedRatio = std::clamp((speedKmh - FADE_START_KMH) / (MAX_SPEED_KMH - FADE_START_KMH), 0.0f, 1.0f);
                const float speedFade  = 1.0f - speedRatio * speedRatio * (3.0f - 2.0f * speedRatio);

                // 再加速では車速の変化が現れる前に一度だけ揺らす。停止からの発進は加速度に合わせる。
                if (!shake.wasDrivingForward)
                {
                    const float movingRatio = std::clamp(speedKmh / FADE_START_KMH, 0.0f, 1.0f);
                    shake.strength          = (std::max)(shake.strength, REACCEL_SHAKE * movingRatio * speedFade);
                }

                // 接地していない車輪のスリップ速度は0。駆動方向に空転した分だけを拾う。
                float slip = 0.0f;
                for (const auto& wheel : m_pCar->GetWheels())
                {
                    if (wheel)
                    {
                        slip = (std::max)(slip, wheel->GetState().longitudinalSlip);
                    }
                }

                const float accelRatio = std::clamp((shake.acceleration - START_ACCEL) / (FULL_ACCEL - START_ACCEL), 0.0f, 1.0f);
                const float slipRatio  = std::clamp(slip / FULL_SLIP, 0.0f, 1.0f);
                target                 = speedFade * accelRatio * std::lerp(0.6f, 1.0f, slipRatio);
            }
            shake.wasDrivingForward = drivingForward;

            const float response = target > shake.strength ? RISE_RESPONSE : DECAY_RESPONSE;
            shake.strength += (target - shake.strength) * (1.0f - std::exp(-response * dt));
            if (target == 0.0f && shake.strength < 0.001f)
            {
                shake.elapsed  = 0.0f;
                shake.strength = 0.0f;
                shake.offset   = DSMath::Vector2::Zero;
                return;
            }

            shake.elapsed += dt;
            shake.offset = Math::CalculateLaunchShake(shake.elapsed, shake.strength);
        }
    }  // namespace Component
}  // namespace Game
