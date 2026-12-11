//インクルード=================================================
#include "TitleCar.h"

#include <algorithm>
#include <array>

#include "Engine/API/TimerAPI.h"
#include "Engine/Game/Component/Rigidbody.h"
#include "Engine/Game/Component/Suspension.h"
#include "Engine/Game/Component/Transform.h"
#include "Engine/Game/Component/Wheel.h"

namespace Game
{
    namespace Object
    {
        namespace
        {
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
        /// タイヤを空転させながらわずかに前進し、グリップが戻った瞬間に加速する。
        /// </summary>
        void TitleCar::FixedUpdate()
        {
            if (!m_autoForward)
            {
                Car::FixedUpdate();
                return;
            }

            if (!m_pBody || !m_pBody->IsActiveInHierarchy() || !m_pTransform)
            {
                return;
            }

            const auto& wheels      = GetWheels();
            const auto& suspensions = GetSuspensions();
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                if (!wheels[i] || !wheels[i]->IsReady() || !suspensions[i])
                {
                    return;
                }
            }

            // 今ステップの接地状態と支持力を確定してから、タイヤを駆動する。
            GameObject::FixedUpdate();
            suspensions[2]->ApplyAntiRoll(*suspensions[0]);
            suspensions[3]->ApplyAntiRoll(*suspensions[1]);

            const float dt         = Utility::Timer::FIXED_DELTA_TIME;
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

            if (spinning)
            {
                // 空転演出用の倍率はこの物理ステップだけに適用する。
                for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
                {
                    wheels[i]->SetLongitudinalStiffness(originalStiffness[i]);
                }
            }

            if (grounded && spinning)
            {
                m_groundedLaunchTime += dt;
            }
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
        /// 自動前進中にタイヤが接地して空転した時間から、空転の進行度を求める。
        /// </summary>
        /// <returns>空転開始を0、グリップの回復を1とする進行度</returns>
        float TitleCar::GetWheelspinProgress() const
        {
            return std::clamp(m_groundedLaunchTime / WHEELSPIN_TIME, 0.0f, 1.0f);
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

            m_autoForward        = enabled;
            m_groundedLaunchTime = 0.0f;
            UpdatePositionConstraints();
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
            if (m_autoForward)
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
