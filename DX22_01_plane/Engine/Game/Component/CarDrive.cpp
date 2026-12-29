//インクルード=================================================
#include "CarDrive.h"

#include <algorithm>
#include <cmath>

#include "Rigidbody.h"

namespace Game
{
    namespace Component
    {
        namespace
        {
            // 発進補助。徐々に立ち上げ、速度の上昇に合わせて弱める。
            constexpr float LAUNCH_START_SPEED  = 10.0f;   // 補助を開始できる速度 (m/s)
            constexpr float LAUNCH_END_SPEED    = 20.0f;   // 補助が終了する速度 (m/s)
            constexpr float LAUNCH_ACCELERATION = 400.0f;  // タイヤに要求する最大の補助加速度 [m/s^2]
            constexpr float LAUNCH_RAMP_TIME    = 2.8f;    // 補助の立ち上がり時間 (秒)
        }  // namespace

        /// <summary>
        /// 駆動力・制動力と発進補助の状態を初期化する。
        /// </summary>
        void CarDrive::ResetState()
        {
            m_driveForce          = 0.0f;
            m_brakeElapsed        = 0.0f;
            m_launchAssistActive  = false;
            m_launchAssistElapsed = 0.0f;
        }

        /// <summary>
        /// 走行状態が変わったときに駆動力をリセットし、低速での前進・後退開始時に発進を補助する。
        /// </summary>
        /// <param name="state">切り替え後の走行状態</param>
        /// <param name="speedSquared">横滑り・上下移動を含む車体の速さの二乗 [m^2/s^2]</param>
        void CarDrive::OnDriveStateChanged(State::CarDriveState::State state, float speedSquared)
        {
            ResetState();

            // 横滑りや落下中を停止とみなさないよう、前後速度ではなく全体の速さで判定する。
            const bool isForwardOrReverse = state == State::CarDriveState::State::Forward || state == State::CarDriveState::State::Reverse;
            const bool isBelowLaunchSpeed = speedSquared <= LAUNCH_START_SPEED * LAUNCH_START_SPEED;
            m_launchAssistActive          = isForwardOrReverse && isBelowLaunchSpeed;
        }

        /// <summary>
        /// 接地判定前に駆動力を更新し、車速制限を反映した駆動力と制動力を求める。
        /// </summary>
        /// <param name="state">現在の走行状態</param>
        /// <param name="forwardSpeed">車体の前後速度（前進が正）[m/s]</param>
        /// <param name="controlsEnabled">操作が有効か。無効時はブレーキをかける。</param>
        /// <param name="deltaTime">固定更新間隔（秒）</param>
        /// <returns>各輪に配分する前の駆動力・制動力と上限速度</returns>
        CarDrive::DriveForces CarDrive::UpdateDriveForces(State::CarDriveState::State state,
                                                          float forwardSpeed,
                                                          bool controlsEnabled,
                                                          float deltaTime)
        {
            UpdateDriveForceRamp(state, deltaTime);

            // 駆動・発進補助の上限速度 [m/s]。前進・バックを個別に調整する（正の値）。
            constexpr float FORWARD_MAX_SPEED = 300.0f;
            constexpr float REVERSE_MAX_SPEED = 10.0f;
            constexpr float BRAKE_FORCE       = 3000.0f;
            constexpr float BRAKE_RAMP_TIME   = 0.15f;  // 最大制動力に達するまでの時間 [秒]

            const float maxSpeed = state == State::CarDriveState::State::Reverse ? REVERSE_MAX_SPEED : FORWARD_MAX_SPEED;

            // 短いブレーキ入力で急に前輪へ荷重が移らないよう、制動力を滑らかに立ち上げる。
            // 操作を無効にしたときは従来どおり即座に最大制動力を使う。
            if (!controlsEnabled)
            {
                m_brakeElapsed = BRAKE_RAMP_TIME;
            }
            else if (state == State::CarDriveState::State::Braking && std::isfinite(deltaTime) && deltaTime > 0.0f)
            {
                m_brakeElapsed = (std::min)(m_brakeElapsed + deltaTime, BRAKE_RAMP_TIME);
            }
            else
            {
                m_brakeElapsed = 0.0f;
            }
            const float brakeProgress = m_brakeElapsed / BRAKE_RAMP_TIME;
            const float brake         = BRAKE_FORCE * brakeProgress * brakeProgress * (3.0f - 2.0f * brakeProgress);

            // タイヤの周速だけでなく車体の実速度でも制限する。上限手前の1 m/sで駆動力を弱める。
            const float speedLimit        = (std::max)(maxSpeed, 0.01f);
            const float driveDirection    = state == State::CarDriveState::State::Reverse ? -1.0f : 1.0f;
            const float speedFade         = std::clamp((speedLimit - forwardSpeed * driveDirection) / (std::min)(speedLimit, 1.0f), 0.0f, 1.0f);
            const float limitedDriveForce = m_driveForce * speedFade;

            return {limitedDriveForce, brake, speedLimit};
        }

        /// <summary>
        /// 発進補助の経過時間を更新し、駆動方向に応じた補助加速度を求める
        /// </summary>
        /// <param name="state">現在の走行状態</param>
        /// <param name="body">車体の剛体</param>
        /// <param name="grounded">今回の接地判定でいずれかの車輪が接地したか</param>
        /// <param name="maxSpeed">現在の駆動方向の上限速度 [m/s]</param>
        /// <param name="deltaTime">固定更新間隔（秒）</param>
        /// <returns>前進を正とする補助加速度 [m/s^2]</returns>
        float CarDrive::CalculateLaunchAssistAcceleration(State::CarDriveState::State state,
                                                          const Rigidbody& body,
                                                          bool grounded,
                                                          float maxSpeed,
                                                          float deltaTime)
        {
            if (!m_launchAssistActive)
            {
                return 0.0f;
            }

            if (!grounded)
            {
                // 空中では発進補助の経過時間を進めない。
                return 0.0f;
            }

            // 横滑り・上下移動も含む車体の速さで、補助の終了を判定する。
            const float speed    = body.GetVelocity().Length();
            const float endSpeed = (std::min)(LAUNCH_END_SPEED, maxSpeed);
            if (!std::isfinite(speed) || !std::isfinite(deltaTime) || deltaTime <= 0.0f || speed >= endSpeed)
            {
                // 一度終了したら、押し続けたまま減速しても補助を再開しない。
                m_launchAssistActive = false;
                return 0.0f;
            }

            // 経過時間を0～1へ変換し、Smoothstep（t*t*(3-2*t)）で補助を滑らかに立ち上げる。
            m_launchAssistElapsed    = (std::min)(m_launchAssistElapsed + deltaTime, LAUNCH_RAMP_TIME);
            const float rampProgress = m_launchAssistElapsed / LAUNCH_RAMP_TIME;
            const float rampScale    = rampProgress * rampProgress * (3.0f - 2.0f * rampProgress);

            // 速度側は逆向きのSmoothstep。終了速度に近づくほど補助が0へ近づく。
            const float speedProgress = std::clamp(speed / endSpeed, 0.0f, 1.0f);
            const float speedScale    = 1.0f - speedProgress * speedProgress * (3.0f - 2.0f * speedProgress);

            // 切り返し時も、新しく入力した駆動方向へ加速する。
            const bool isForward       = state == State::CarDriveState::State::Forward;
            const float driveDirection = isForward ? 1.0f : -1.0f;
            // 補助単体で1ステップ中に終了速度を越えないよう、残りの速度差でも制限する。
            return driveDirection * (std::min)(LAUNCH_ACCELERATION * rampScale * speedScale, (endSpeed - speed) / deltaTime);
        }

        /// <summary>
        /// 走行状態に応じて、車の駆動力を徐々に立ち上げる内部関数
        /// </summary>
        /// <param name="state">現在の走行状態</param>
        /// <param name="deltaTime">固定更新間隔（秒）</param>
        void CarDrive::UpdateDriveForceRamp(State::CarDriveState::State state, float deltaTime)
        {
            // 接地点で駆動するため、重心の高い車体が発進時に後転しない強さにする。
            constexpr float ENGINE_FORCE            = 1500.0f;
            constexpr float DRIVE_FORCE_CHANGE_RATE = 8000.0f;

            if (!std::isfinite(deltaTime) || deltaTime <= 0.0f)
            {
                m_driveForce = 0.0f;
                return;
            }

            float targetForce = 0.0f;
            switch (state)
            {
                case State::CarDriveState::State::Forward:
                    targetForce = ENGINE_FORCE;
                    break;
                case State::CarDriveState::State::Reverse:
                    targetForce = -ENGINE_FORCE;
                    break;
                case State::CarDriveState::State::Coasting:
                case State::CarDriveState::State::Braking:
                    m_driveForce = 0.0f;
                    return;
            }

            const float maxChange = DRIVE_FORCE_CHANGE_RATE * deltaTime;
            m_driveForce += std::clamp(targetForce - m_driveForce, -maxChange, maxChange);
        }
    }  // namespace Component
}  // namespace Game
