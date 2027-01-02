//インクルード=================================================
#include "CarEffect.h"

#include <algorithm>
#include <cmath>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Game/Object/Car.h"
#include "Engine/Game/Object/TitleCar.h"
#include "Engine/Game/State/CarDriveTypes.h"
#include "Engine/Utility/Timer.h"
#include "Rigidbody.h"
#include "Suspension.h"
#include "Transform.h"

namespace Game
{
    namespace Component
    {
        namespace
        {
            constexpr float LAUNCH_MAX_SPEED     = 20.0f;  // 急加速を検出する上限車速 [m/s]
            constexpr float LAUNCH_ACCELERATION  = 3.0f;   // 噴き上げを開始する加速度 [m/s²]
            constexpr float LAUNCH_REARM_ACCEL   = 0.8f;   // 次の急加速を受け付ける加速度 [m/s²]
            constexpr float LAUNCH_RESPONSE_TIME = 0.08f;  // 加速度を平滑化する時間 [s]
        }  // namespace

        /// <summary>
        /// 車両の演出に使う発生元を設定する。
        /// </summary>
        /// <param name="owner">砂埃を発生させる車両</param>
        /// <param name="emitter">接地点から粒子を発生させるコンポーネント</param>
        CarEffect::CarEffect(Game::Object::GameObject& owner, my::observer_ptr<ParticleEmitter> emitter) :
            CarComponent(owner),
            m_pGroundBody(nullptr),
            m_pEmitter(emitter),
            m_wheels {}
        {}

        /// <summary>
        /// 次の発生から使用する設定を変更する。
        /// </summary>
        /// <param name="effects">走行・急発進・着地のエフェクト。いずれかが未設定の場合は現在の設定を維持する。</param>
        void CarEffect::SetEffects(const Data::CarParticleEffects& effects)
        {
            if (!effects.IsValid())
            {
                return;
            }

            // 発進時の設定を差し替えるときは、前の設定の残り時間を引き継がない。
            if (m_effects.launch != effects.launch)
            {
                m_launchPlayback.Stop();
            }

            m_effects = effects;
        }

        /// <summary>
        /// 接地判定に使う地面を変更したときは、以前の接地履歴を引き継がない。
        /// </summary>
        /// <param name="groundBody">砂地の接地判定に使う剛体</param>
        void CarEffect::SetGroundBody(my::observer_ptr<Rigidbody> groundBody)
        {
            if (m_pGroundBody != groundBody)
            {
                ResetWheelHistory();
            }

            m_pGroundBody = groundBody;
        }

        /// <summary>
        /// 再配置を着地や急発進として扱わないようにする。
        /// </summary>
        void CarEffect::OnVehicleReset()
        {
            ResetWheelHistory();
        }

        /// <summary>
        /// 車体の再配置前の接地、滞空、発進を次の固定更新へ持ち越さない。
        /// </summary>
        void CarEffect::ResetWheelHistory()
        {
            m_wheels = {};
            m_airborneTime.reset();
            m_launchBurst  = false;
            m_landingBurst = false;

            ResetLaunchDust();
        }

        /// <summary>
        /// 無効中の移動を次の接地点に持ち越さないようにする。
        /// </summary>
        void CarEffect::OnDisable()
        {
            ResetWheelHistory();
        }

        /// <summary>
        /// 今回の固定更新で発生する砂埃と発進・着地音のタイミングを決める。
        /// </summary>
        void CarEffect::FixedUpdate()
        {
            // 発進音と着地音に使うフラグは、発生した固定ステップだけ有効にする。
            m_launchBurst  = false;
            m_landingBurst = false;

            EmitFromWheels();
        }

        /// <summary>
        /// 着地した車輪から砂を弾き、接地中は車速と急加速に応じて砂埃を発生させる。
        /// </summary>
        void CarEffect::EmitFromWheels()
        {
            if (!m_effects.IsValid() || !m_pCar || !m_pEmitter || !m_pEmitter->IsActiveInHierarchy() || !m_pGroundBody
                || m_pGroundBody->IsPendingDestroy())
            {
                m_wheels = {};
                m_airborneTime.reset();
                ResetLaunchDust();
                return;
            }

            const auto& suspensions = m_pCar->GetSuspensions();
            if (m_pCar->CountGroundedWheels() == 0)
            {
                // 全輪が地面を離れたとき、または初期落下の開始時から滞空時間を計る。
                if (m_airborneTime.has_value()
                    || std::any_of(suspensions.begin(),
                                   suspensions.end(),
                                   [](const auto& suspension)
                                   {
                                       return suspension && suspension->GetState().wasGrounded;
                                   }))
                {
                    m_airborneTime = m_airborneTime.value_or(0.0f) + Utility::Timer::FIXED_DELTA_TIME;
                }

                // 空中では滞空時間だけを引き継ぎ、接地中の履歴を破棄する。
                m_wheels = {};
                ResetLaunchDust();
                return;
            }

            // 最初の接地ステップで滞空時間を使い切り、後から接地する車輪での再発生を防ぐ。
            constexpr float MIN_LANDING_AIR_TIME = 0.15f;
            const float airborneTime             = m_airborneTime.value_or(0.0f);
            m_airborneTime.reset();

            const auto ground    = m_pGroundBody->GetActorHandle();
            const float speed    = m_pCar->CalculatePlanarSpeedMps();
            const float strength = std::clamp((speed - DUST_START_SPEED) / (DUST_FULL_SPEED - DUST_START_SPEED), 0.0f, 1.0f);

            // 発進の判定と再生時間の更新は車両ごとに1回行い、発生数を各輪で共有する。
            const auto driveState = m_pCar->GetDriveState();
            const bool driving    = driveState == State::DriveState::Forward || driveState == State::DriveState::Reverse;
            const bool spinning   = m_pTitleCar && m_pTitleCar->IsWheelSpinning();
            const int launchCount = UpdateLaunchDustCount(speed, driving, spinning);

            // 発進時は、前進・後退に合わせて砂を蹴り出す向きを切り替える。
            Common::Math::Vector3 driveDirection = Common::Math::Vector3::Zero;
            if (launchCount > 0)
            {
                if (const auto transform = m_pCar->FindComponent<Transform>())
                {
                    const float sign = driveState == State::DriveState::Reverse ? -1.0f : 1.0f;
                    driveDirection   = transform->GetForward() * sign;
                }
            }

            // 低速では砂を少しずつ蹴り、高速になるほど単位時間あたりの発生数を大きく増やす。
            const float rate = m_effects.driving->emitter.emissionRate * strength * (0.5f + 0.5f * strength);

            for (std::size_t i = 0; i < suspensions.size(); ++i)
            {
                auto& wheel            = m_wheels[i];
                const auto& suspension = suspensions[i];
                const auto centre      = suspension ? suspension->FindTreadContactCentre(ground) : std::nullopt;

                // 砂地から離れた区間をまたいで接地点の移動量を計算しない。
                if (!centre)
                {
                    wheel.previous.reset();
                    continue;
                }

                const auto& contact = suspension->GetState();
                if (!wheel.previous || !contact.wasGrounded)
                {
                    // 短い浮き上がりは除き、滞空時間が1秒に達するまで着地の強さを増やす。
                    if (airborneTime >= MIN_LANDING_AIR_TIME)
                    {
                        m_landingBurst     = true;
                        const float impact = (std::min)(airborneTime, 1.0f);
                        const Data::ParticleSpawn spawn {contact.hitPosition, contact.hitNormal, Common::Math::Vector3::Zero, impact};
                        m_pEmitter->Emit(m_effects.landing, spawn, m_effects.landing->emitter.burstCount);
                    }

                    // 通常の走行砂煙は次の更新から車輪ごとにタイミングをずらす。
                    wheel.remainder = static_cast<float>(i) / WHEEL_COUNT;
                }
                else
                {
                    const int count = ParticleEmitter::Accumulate(rate, wheel.remainder);
                    if (count > 0)
                    {
                        // 後退や横滑りでも接地点の移動方向の後ろへ砂を残す。
                        const auto motion = *centre - *wheel.previous;
                        const Data::ParticleSpawn spawn {*centre, contact.hitNormal, {motion.x, 0.0f, motion.z}, strength};
                        m_pEmitter->Emit(m_effects.driving, spawn, count);
                    }
                }

                // 発進時の砂煙は走行・着地の砂煙に重ねて出せる。
                if (launchCount > 0)
                {
                    m_pEmitter->Emit(m_effects.launch, {*centre, contact.hitNormal, driveDirection}, launchCount);
                }

                wheel.previous = centre;
            }
        }

        /// <summary>
        /// 砂埃の状態をリセット
        /// </summary>
        void CarEffect::ResetLaunchDust()
        {
            m_previousSpeed.reset();
            m_launchAcceleration = 0.0f;
            m_launchPlayback.Stop();
            m_launchArmed = true;
        }

        /// <summary>
        /// 駆動中の車速の伸びから急加速を検出し、この固定ステップで各輪から出す個数を返す内部関数
        /// </summary>
        /// <param name="speed">現在の車速 [m/s]</param>
        /// <param name="isDriving">駆動中かどうか</param>
        /// <param name="isWheelSpinning">タイトル演出で車輪が空転しているかどうか</param>
        /// <returns>この固定ステップで出す個数</returns>
        int CarEffect::UpdateLaunchDustCount(float speed, bool isDriving, bool isWheelSpinning)
        {
            constexpr float DT        = Utility::Timer::FIXED_DELTA_TIME;
            const float previousSpeed = m_previousSpeed.value_or(speed);
            m_previousSpeed           = speed;

            if (!isDriving)
            {
                m_launchAcceleration = 0.0f;
                m_launchPlayback.Stop();
                m_launchArmed = true;
                return 0;
            }

            // 路面の細かな凹凸による車速の揺れで急発進と判定しないよう、加速度を平滑化する。
            const float acceleration = (speed - previousSpeed) / DT;
            m_launchAcceleration     = std::lerp(m_launchAcceleration, acceleration, DT / (LAUNCH_RESPONSE_TIME + DT));

            if (!m_launchPlayback.IsPlaying())
            {
                // 加速と空転が収まるまで、次の噴き上げを受け付けない。
                if (m_launchAcceleration <= LAUNCH_REARM_ACCEL && !isWheelSpinning)
                {
                    m_launchArmed = true;
                }

                // タイトル演出の空転中は、車速が伸びなくても発進時の砂煙を出す。
                if (!m_launchArmed || previousSpeed > LAUNCH_MAX_SPEED || (!isWheelSpinning && m_launchAcceleration < LAUNCH_ACCELERATION))
                {
                    return 0;
                }

                m_launchArmed = false;
                m_launchBurst = true;
                m_launchPlayback.Play();
            }

            // 最初の噴き上げと、その後に続く砂煙の発生数をまとめて求める。
            return m_launchPlayback.Advance(m_effects.launch->emitter);
        }
    }  // namespace Component
}  // namespace Game
