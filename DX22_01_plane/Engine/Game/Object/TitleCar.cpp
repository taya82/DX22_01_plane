//インクルード=================================================
#include "TitleCar.h"

#include <algorithm>
#include <array>

#include "Engine/API/AudioManagerAPI.h"
#include "Engine/API/TimerAPI.h"
#include "Engine/Game/Component/Rigidbody.h"
#include "Engine/Game/Component/Suspension.h"
#include "Engine/Game/Component/Transform.h"
#include "Engine/Game/Component/Wheel.h"
#include "Engine/Game/Component/WheelCollider.h"

namespace Game
{
    namespace Object
    {
        namespace
        {
            constexpr float DRIVE_IN_DISTANCE   = 18.0f;   // 着地点の後方から走り込む距離 [m]
            constexpr float DRIVE_IN_TIME       = 2.0f;    // 停車までの時間 [秒]
            constexpr float WHEELSPIN_TIME      = 0.8f;    // 接地してからグリップが戻るまで [秒]
            constexpr float WHEELSPIN_GRIP      = 0.002f;  // 空転中の前後剛性の倍率
            constexpr float WHEELSPIN_SPEED     = 12.0f;   // 空転中のタイヤ周速の目安 [m/s]
            constexpr float DRIVE_FORCE         = 2000.0f;  // 4輪合計の駆動力 [N]
            constexpr float LAUNCH_ACCELERATION = 18.0f;   // グリップ回復後の発進補助 [m/s²]
            constexpr float LAUNCH_SPEED        = 22.0f;   // 発進補助の終了速度 [m/s]
        }

        /// <summary>
        /// 待機中は水平移動を固定し、落下とサスペンションの動きは許可する。
        /// </summary>
        void TitleCar::OnAwake()
        {
            Car::OnAwake();

            m_pBody = FindComponent<Component::Rigidbody>();
            UpdatePositionConstraints();
            SetControlsEnabled(false);
        }

        /// <summary>
        /// 空転中にタイトルを離れた場合もループを止める。
        /// </summary>
        void TitleCar::OnDisable()
        {
            SetWheelspinSound(false);
            Car::OnDisable();
        }

        /// <summary>
        /// 登場時は着地点まで走り込み、ステージ決定時はタイヤを空転させてから発進する。
        /// </summary>
        void TitleCar::FixedUpdate()
        {
            if (!m_pBody || !m_pBody->IsActiveInHierarchy() || !m_pTransform || !AreWheelsReady())
            {
                return;
            }

            const float dt       = Utility::Timer::FIXED_DELTA_TIME;
            const bool drivingIn = IsDrivingIn();
            if (!drivingIn && !m_autoForward)
            {
                // タイトルの落下中は操作を禁止しているため、車体の着地音もここで更新する。
                Car::FixedUpdate();
                UpdateDrivingSounds(dt, false);
                return;
            }

            if (drivingIn)
            {
                UpdateDriveIn(dt);
            }

            const auto& wheels      = GetWheels();
            const auto& suspensions = GetSuspensions();

            // 今ステップの接地状態と支持力を確定してから、タイヤを駆動する。
            GameObject::FixedUpdate();
            suspensions[2]->ApplyAntiRoll(*suspensions[0]);
            suspensions[3]->ApplyAntiRoll(*suspensions[1]);

            if (drivingIn)
            {
                Component::Wheel::SimulateVehicle(*this, dt);
                UpdateDrivingSounds(dt, false);
                return;
            }

            const bool grounded    = CountGroundedWheels() > 0;
            const bool spinning    = m_groundedLaunchTime < WHEELSPIN_TIME;
            const float wheelSpeed = spinning ? WHEELSPIN_SPEED : LAUNCH_SPEED;

            // 空転中は通常の駆動力だけを与え、グリップ回復後に発進補助を加える。
            float assistAcceleration = 0.0f;
            if (grounded && !spinning)
            {
                const float forwardSpeed = m_pBody->GetVelocity().Dot(m_pTransform->GetForward());
                assistAcceleration       = std::clamp((LAUNCH_SPEED - forwardSpeed) / dt, 0.0f, LAUNCH_ACCELERATION);
            }

            std::array<float, WHEEL_COUNT> originalStiffness {};
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                // タイヤには駆動力を伝えたまま、路面へ伝わる前後力だけを弱める。
                if (spinning)
                {
                    originalStiffness[i] = wheels[i]->GetSettings().longitudinalStiffness;
                    wheels[i]->SetLongitudinalStiffness(originalStiffness[i] * WHEELSPIN_GRIP);
                }
                wheels[i]->SetDriveForces(DRIVE_FORCE / WHEEL_COUNT, 0.0f, wheelSpeed);
            }

            Component::Wheel::SimulateVehicle(*this, dt, assistAcceleration);
            UpdateDrivingSounds(dt, false);

            if (spinning)
            {
                // 空転演出用の倍率はこの物理ステップだけに適用する。
                for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
                {
                    wheels[i]->SetLongitudinalStiffness(originalStiffness[i]);
                }
            }

            SetWheelspinSound(grounded && spinning);
            if (grounded && spinning)
            {
                m_groundedLaunchTime += dt;
                if (HasLaunched())
                {
                    SetWheelspinSound(false);
                    API::Audio().Play("SandLaunchSE");
                }
            }
        }

        /// <summary>
        /// 車の向きを保ったまま着地点の後方へ配置し、走り込みを始める。
        /// </summary>
        /// <param name="stopPosition">タイトルでの着地点</param>
        void TitleCar::StartDriveIn(const DirectX::SimpleMath::Vector3& stopPosition)
        {
            if (!m_pBody || !m_pTransform)
            {
                return;
            }

            m_stopPosition    = stopPosition;
            m_driveInTimeLeft = DRIVE_IN_TIME;
            auto position     = stopPosition - m_pTransform->GetForward() * DRIVE_IN_DISTANCE;
            m_pBody->MovePosition(position);

            // 各タイヤの下を調べ、最初のタイヤが路面に触れる高さから走り出す。
            constexpr float probeHeight = 30.0f;
            float heightOffset          = -probeHeight;
            for (const auto& suspension : GetSuspensions())
            {
                if (!suspension || !suspension->GetCollider())
                {
                    continue;
                }
                const auto& settings = suspension->GetSettings();
                const auto anchor    = settings.localAnchor + DirectX::SimpleMath::Vector3::UnitY * probeHeight;
                if (auto hit = suspension->GetCollider()->SweepGround(anchor, probeHeight * 2.0f))
                {
                    heightOffset = (std::max)(heightOffset, probeHeight + settings.restLength - hit->distance);
                }
            }
            if (heightOffset > -probeHeight)
            {
                position.y += heightOffset;
                m_pBody->MovePosition(position);
            }

            m_pBody->AddConstraints(Component::RigidbodyConstraints::FreezeRotation);
            UpdatePositionConstraints();
        }

        /// <summary>
        /// 接地直後の空転演出中かどうかを返す。
        /// </summary>
        /// <returns>空転演出中かどうか</returns>
        bool TitleCar::IsWheelSpinning() const
        {
            return m_autoForward && CountGroundedWheels() > 0 && m_groundedLaunchTime < WHEELSPIN_TIME;
        }

        /// <summary>
        /// 自動前進の空転区間を終えたかどうかを返す。
        /// </summary>
        /// <returns>グリップが戻って発進したかどうか</returns>
        bool TitleCar::HasLaunched() const
        {
            return m_autoForward && m_groundedLaunchTime >= WHEELSPIN_TIME;
        }

        /// <summary>
        /// 自動前進中にタイヤが接地して空転した時間から、空転の進行度を求める。
        /// </summary>
        /// <returns>空転開始を0、グリップの回復を1とする進行度</returns>
        float TitleCar::GetWheelspinProgress() const
        {
            return std::clamp(m_groundedLaunchTime / WHEELSPIN_TIME, 0.0f, 1.0f);
        }

        /// <summary>
        /// 自動前進中は前進入力を常にオンにするかどうかを返す。
        /// </summary>
        /// <returns>オンにするかどうか</returns>
        State::CarDriveState::State TitleCar::GetDriveState() const
        {
            if (m_autoForward)
            {
                return State::CarDriveState::State::Forward;
            }
            return Car::GetDriveState();
        }

        /// <summary>
        /// 自動前進を有効にするかどうかを設定する。
        /// </summary>
        /// <param name="enabled">有効にするかどうか</param>
        void TitleCar::SetAutoForward(bool enabled)
        {
            if (m_autoForward == enabled)
            {
                return;
            }

            SetWheelspinSound(false);
            m_autoForward        = enabled;
            m_groundedLaunchTime = 0.0f;
            UpdatePositionConstraints();
        }

        /// <summary>
        /// タイトルの空転中だけ砂を削る音を鳴らし、離地時と発進時に止める。
        /// </summary>
        /// <param name="playing">接地して空転中かどうか</param>
        void TitleCar::SetWheelspinSound(bool playing)
        {
            if (m_wheelspinSoundPlaying == playing)
            {
                return;
            }

            m_wheelspinSoundPlaying = playing;
            if (playing)
            {
                API::Audio().Play("SandSlipSE");
            }
            else
            {
                API::Audio().Stop("SandSlipSE");
            }
        }

        /// <summary>
        /// 残り時間の二乗に合わせて距離を縮め、着地点で水平移動を固定する内部関数
        /// </summary>
        /// <param name="deltaTime">固定更新間隔 [秒]</param>
        void TitleCar::UpdateDriveIn(float deltaTime)
        {
            m_driveInTimeLeft     = (std::max)(m_driveInTimeLeft - deltaTime, 0.0f);
            const float remaining = m_driveInTimeLeft / DRIVE_IN_TIME;
            const auto position   = m_pTransform->GetPosition();
            auto target           = m_stopPosition - m_pTransform->GetForward() * (DRIVE_IN_DISTANCE * remaining * remaining);
            target.y              = position.y;

            auto velocity = (target - position) / deltaTime;
            velocity.y    = m_pBody->GetVelocity().y;
            if (!IsDrivingIn())
            {
                m_pBody->MovePosition(target);
                velocity.x = 0.0f;
                velocity.z = 0.0f;
                m_pBody->RemoveConstraints(Component::RigidbodyConstraints::FreezeRotation);
                UpdatePositionConstraints();
            }
            m_pBody->SetVelocity(velocity);
        }

        /// <summary>
        /// 位置制約を更新する内部関数
        /// </summary>
        void TitleCar::UpdatePositionConstraints()
        {
            if (!m_pBody)
            {
                return;
            }

            using Constraints = Component::RigidbodyConstraints;
            if (IsDrivingIn() || m_autoForward)
            {
                m_pBody->RemoveConstraints(Constraints::FreezePositionX);
                m_pBody->RemoveConstraints(Constraints::FreezePositionZ);
            }
            else
            {
                m_pBody->AddConstraints(Constraints::FreezePositionX);
                m_pBody->AddConstraints(Constraints::FreezePositionZ);
            }
        }
    }  // namespace Object
}  // namespace Game
