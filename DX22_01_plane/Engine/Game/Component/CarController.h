#pragma once

#include "Component.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/State/CarDriveTypes.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 車両の操作入力を取得し、入力方向と前後速度から走行状態を決めるコンポーネント
        /// </summary>
        class CarController : public Component
        {
            TYPE_INFO(CarController, &Component::s_typeInfo);

        public:
            using Component::Component;

            void Update() override;
            void ResetState();
            [[nodiscard]] State::DriveState UpdateDriveState(float forwardSpeed);

        public:
            // --- ゲッター ---

            [[nodiscard]] State::DriveInput GetDriveInput() const
            {
                return m_driveInput;
            }

            [[nodiscard]] float GetSteeringInput() const
            {
                return m_steeringInput;
            }

            [[nodiscard]] State::DriveState GetDriveState() const
            {
                return m_driveState;
            }

        protected:
            void OnDisable() override;

        private:
            State::DriveInput m_driveInput = State::DriveInput::None;
            float m_steeringInput          = 0.0f;  // 左=-1、中央=0、右=1
            State::DriveState m_driveState = State::DriveState::Coasting;
        };
    }  // namespace Component
}  // namespace Game
