#pragma once

#include "CarComponent.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/State/CarDriveTypes.h"

namespace Game
{
    namespace Component
    {
        class Rigidbody;

        /// <summary>
        /// 車両全体の駆動力・制動力と発進補助を計算するコンポーネント
        /// </summary>
        class CarDrive : public CarComponent
        {
            TYPE_INFO(CarDrive, &CarComponent::s_typeInfo);

        public:
            using CarComponent::CarComponent;

            // 各輪に配分する前の車両全体の値
            struct DriveForces
            {
                float driveForce;  // 駆動力（前進が正）[N]
                float brakeForce;  // 制動力 [N]
                float speedLimit;  // 駆動方向の上限速度 [m/s]
            };

        public:
            void OnVehicleReset() override;

            void ResetState();
            void OnDriveStateChanged(State::DriveState state, float speedSquared);

            [[nodiscard]] DriveForces UpdateDriveForces(State::DriveState state, float forwardSpeed, bool controlsEnabled, float deltaTime);

            [[nodiscard]] float CalculateLaunchAssistAcceleration(State::DriveState state,
                                                                  const Rigidbody& body,
                                                                  bool grounded,
                                                                  float maxSpeed,
                                                                  float deltaTime);

        private:
            float m_driveForce   = 0.0f;
            float m_brakeElapsed = 0.0f;  // ブレーキ入力の継続時間 [秒]

            // 発進補助
            bool m_launchAssistActive   = false;
            float m_launchAssistElapsed = 0.0f;

        private:
            void UpdateDriveForceRamp(State::DriveState state, float deltaTime);
        };
    }  // namespace Component
}  // namespace Game
