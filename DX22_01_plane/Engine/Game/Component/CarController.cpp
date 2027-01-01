//インクルード=================================================
#include "CarController.h"

#include <algorithm>
#include <cmath>

// API
#include "Engine/API/InputManagerAPI.h"

namespace Game
{
    namespace Component
    {
        namespace
        {
            constexpr float TRIGGER_THRESHOLD      = 0.12f;
            constexpr float STICK_DEAD_ZONE        = 0.2f;
            constexpr float DIRECTION_SWITCH_SPEED = 2.0f;  // 制動から逆方向の駆動に切り替える車速 [m/s]

            /// <summary>
            /// 進行方向と逆の入力があった場合は、十分に減速してから駆動方向を切り替える。
            /// </summary>
            /// <param name="input">駆動方向の入力</param>
            /// <param name="forwardSpeed">車体の前後速度（前進が正）[m/s]</param>
            /// <returns>今回の物理ステップで使用する走行状態</returns>
            State::DriveState ResolveDriveState(State::DriveInput input, float forwardSpeed)
            {
                if (!std::isfinite(forwardSpeed))
                {
                    return State::DriveState::Coasting;
                }

                switch (input)
                {
                    case State::DriveInput::Forward:
                        return forwardSpeed < -DIRECTION_SWITCH_SPEED ? State::DriveState::Braking : State::DriveState::Forward;
                    case State::DriveInput::Reverse:
                        return forwardSpeed > DIRECTION_SWITCH_SPEED ? State::DriveState::Braking : State::DriveState::Reverse;
                    case State::DriveInput::None:
                        return State::DriveState::Coasting;
                }
                return State::DriveState::Coasting;
            }
        }  // namespace

        /// <summary>
        /// キーボードとゲームパッドから駆動方向と操舵入力を取得する。
        /// </summary>
        void CarController::Update()
        {
            m_driveInput    = State::DriveInput::None;
            m_steeringInput = 0.0f;
            auto& input     = API::Input();
            if (input.IsGameplayInputBlocked())
            {
                return;
            }

            // トリガーはW/S相当の入力として扱い、前進と後退の同時入力では前進を優先する。
            if (input.IsKeyPress(VK_W) || input.IsRightTrigger() > TRIGGER_THRESHOLD)
            {
                m_driveInput = State::DriveInput::Forward;
            }
            else if (input.IsKeyPress(VK_S) || input.IsLeftTrigger() > TRIGGER_THRESHOLD)
            {
                m_driveInput = State::DriveInput::Reverse;
            }

            // キーボード操作を優先し、D/Aが押されていないときは左スティックを使う。
            if (input.IsKeyPress(VK_D))
            {
                m_steeringInput = 1.0f;
            }
            else if (input.IsKeyPress(VK_A))
            {
                m_steeringInput = -1.0f;
            }
            else
            {
                const float stickX    = std::clamp(input.IsLeftAnalogStick().x, -1.0f, 1.0f);
                const float magnitude = std::abs(stickX);
                if (magnitude > STICK_DEAD_ZONE)
                {
                    // デッドゾーンの境界を0、最大入力を1として連続的に変換する。
                    m_steeringInput = std::copysign((magnitude - STICK_DEAD_ZONE) / (1.0f - STICK_DEAD_ZONE), stickX);
                }
            }
        }

        /// <summary>
        /// 駆動力を計算する直前に、最新の前後速度で走行状態を更新する。
        /// </summary>
        /// <param name="forwardSpeed">車体の前後速度（前進が正）[m/s]</param>
        /// <returns>更新後の走行状態</returns>
        State::DriveState CarController::UpdateDriveState(float forwardSpeed)
        {
            // Update後にUIが入力を遮断した場合も、この物理ステップから無入力にする。
            if (!IsActiveInHierarchy() || API::Input().IsGameplayInputBlocked())
            {
                ResetState();
                return m_driveState;
            }

            m_driveState = ResolveDriveState(m_driveInput, forwardSpeed);
            return m_driveState;
        }

        /// <summary>
        /// 操作入力を解除し、走行状態を惰性走行に戻す。
        /// </summary>
        void CarController::ResetState()
        {
            m_driveInput    = State::DriveInput::None;
            m_steeringInput = 0.0f;
            m_driveState    = State::DriveState::Coasting;
        }

        /// <summary>
        /// 操作再開時に無効化前の入力を持ち越さないようにする。
        /// </summary>
        void CarController::OnDisable()
        {
            ResetState();
        }
    }  // namespace Component
}  // namespace Game
