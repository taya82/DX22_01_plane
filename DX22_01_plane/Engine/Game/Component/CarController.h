#pragma once

#include "CarComponent.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/State/CarDriveTypes.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 車両の操作入力を取得し、走行状態と操舵角を更新するコンポーネント
        /// </summary>
        class CarController : public CarComponent
        {
            TYPE_INFO(CarController, &CarComponent::s_typeInfo);

        public:
            using CarComponent::CarComponent;

            void Update() override;
            void OnVehicleReset() override;

            [[nodiscard]] State::DriveState UpdateControls(float forwardSpeed, float deltaTime);

        public:
            // --- ゲッター ---

            [[nodiscard]] State::DriveInput GetDriveInput() const
            {
                return m_driveInput;
            }

            [[nodiscard]] State::DriveState GetDriveState() const
            {
                return m_driveState;
            }

            [[nodiscard]] float GetWheelSteeringAngle() const
            {
                return m_wheelSteeringAngle;
            }

        protected:
            void OnDisable() override;

        private:
            State::DriveInput m_driveInput = State::DriveInput::None;
            float m_steeringInput          = 0.0f;  // 左=-1、中央=0、右=1

            State::DriveState m_driveState = State::DriveState::Coasting;
            float m_wheelSteeringAngle     = 0.0f;  // 物理用の内側前輪の操舵角 [rad]
            float m_steeringAngularSpeed   = 0.0f;  // 操舵角の変化速度 [rad/s]

        private:
            void ResetState();
            void ClearInput();
            void UpdateWheelSteering(float deltaTime);
        };
    }  // namespace Component
}  // namespace Game
