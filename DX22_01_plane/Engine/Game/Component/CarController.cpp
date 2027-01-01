//インクルード=================================================
#include "CarController.h"

#include <algorithm>
#include <cmath>

#include "Engine/Game/Math/CarSteering.h"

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

            constexpr float STEERING_RESPONSE        = 11.0f;  // 臨界減衰の応答係数 [1/s]
            constexpr float STEERING_RETURN_RESPONSE = 13.5f;  // 操舵を中央に戻すときの応答係数 [1/s]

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
            ClearInput();
            auto& input = API::Input();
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
        /// 駆動力を計算する直前に、走行状態と操舵角を同じ物理ステップで更新する。
        /// </summary>
        /// <param name="forwardSpeed">車体の前後速度（前進が正）[m/s]</param>
        /// <param name="deltaTime">固定更新間隔（秒）</param>
        /// <returns>更新後の走行状態</returns>
        State::DriveState CarController::UpdateControls(float forwardSpeed, float deltaTime)
        {
            if (!IsActiveInHierarchy())
            {
                ResetState();
                return m_driveState;
            }

            // Update後にUIが入力を遮断した場合も、操舵角は無入力時と同じ速さで中央に戻す。
            if (API::Input().IsGameplayInputBlocked())
            {
                ClearInput();
            }

            m_driveState = ResolveDriveState(m_driveInput, forwardSpeed);
            UpdateWheelSteering(deltaTime);
            return m_driveState;
        }

        /// <summary>
        /// 再配置前の入力と操舵角を次の物理ステップに持ち越さないようにする。
        /// </summary>
        void CarController::OnVehicleReset()
        {
            ResetState();
        }

        /// <summary>
        /// 操作入力を解除し、走行状態と操舵角、操舵角速度を初期化する。
        /// </summary>
        void CarController::ResetState()
        {
            ClearInput();
            m_driveState           = State::DriveState::Coasting;
            m_wheelSteeringAngle   = 0.0f;
            m_steeringAngularSpeed = 0.0f;
        }

        /// <summary>
        /// 操作再開時に無効化前の入力を持ち越さないようにする。
        /// </summary>
        void CarController::OnDisable()
        {
            ResetState();
        }

        /// <summary>
        /// 駆動方向と操舵入力だけを無入力に戻す。
        /// </summary>
        void CarController::ClearInput()
        {
            m_driveInput    = State::DriveInput::None;
            m_steeringInput = 0.0f;
        }

        /// <summary>
        /// 操舵入力から内側前輪の目標角度を求め、舵角を滑らかに更新する。
        /// </summary>
        /// <param name="deltaTime">固定更新間隔（秒）</param>
        void CarController::UpdateWheelSteering(float deltaTime)
        {
            if (!std::isfinite(m_steeringInput) || !std::isfinite(deltaTime) || deltaTime <= 0.0f)
            {
                return;
            }

            const float targetAngle = std::clamp(m_steeringInput, -1.0f, 1.0f) * DirectX::XMConvertToRadians(Math::CarSteering::MAX_STEERING_DEGREES);

            // 臨界減衰の解析解で角度と角速度を更新し、切り返しでも角速度を連続させる。
            const float response   = targetAngle == 0.0f ? STEERING_RETURN_RESPONSE : STEERING_RESPONSE;
            const float offset     = m_wheelSteeringAngle - targetAngle;
            const float slope      = m_steeringAngularSpeed + response * offset;
            const float decay      = std::exp(-response * deltaTime);
            m_wheelSteeringAngle   = targetAngle + (offset + slope * deltaTime) * decay;
            m_steeringAngularSpeed = (m_steeringAngularSpeed - response * slope * deltaTime) * decay;
        }
    }  // namespace Component
}  // namespace Game
