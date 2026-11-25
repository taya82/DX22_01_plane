#pragma once

#include <array>
#include <my/observer_ptr.h>

#include "GameObject.h"
#include "engine/common/TypeInfoMacro.h"
#include "engine/game/data/SuspensionTuningProfile.h"
#include "engine/game/state/CarDriveState.h"

namespace Game
{
    namespace Component
    {
        class DesertRenderer;
        class Rigidbody;
        class Suspension;
        class Wheel;
    }  // namespace Component

    namespace Object
    {
        class Car : public GameObject
        {
            TYPE_INFO(Car, &GameObject::s_typeInfo);

        public:
            static constexpr std::size_t WHEEL_COUNT = 4;

        public:
            Car(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);

            void Update() override;
            void FixedUpdate() override;

            void ApplyTuningProfile(const Data::SuspensionTuningProfile& profile);

            std::size_t CountGroundedWheels() const;
            [[nodiscard]] float CalculatePlanarSpeedMps() const;

        public:
            // --- ゲッター ---

            [[nodiscard]] State::CarDriveState::State GetDriveState() const
            {
                return m_driveState.GetState();
            }

            [[nodiscard]] const std::array<my::observer_ptr<Component::Suspension>, WHEEL_COUNT>& GetSuspensions() const
            {
                return m_suspensions;
            }

            [[nodiscard]] const std::array<my::observer_ptr<Component::Wheel>, WHEEL_COUNT>& GetWheels() const
            {
                return m_wheels;
            }

            [[nodiscard]] Data::SuspensionTuningProfile GetTuningProfile() const
            {
                return CollectTuning();
            }

            // --- セッター ---

            void SetTrackSurface(my::observer_ptr<Component::DesertRenderer> surface)
            {
                m_pTrackSurface = surface;
                m_beginTrackRun = true;
            }

        protected:
            void OnAwake() override;
            void OnDestroy() override;
            void OnDisable() override;

        private:
            // 入力の意図を保持する。実際の走行状態はCarDriveStateが管理する。
            struct ControlInput
            {
                State::CarDriveState::Input drive = State::CarDriveState::Input::None;
                float steering                    = 0.0f;  // 左=-1、中央=0、右=1
            };

        private:
            // 車体と足回り。両配列の順序は前右・後右・前左・後左。
            my::observer_ptr<Component::Rigidbody> m_pRigidbody;
            std::array<my::observer_ptr<Component::Suspension>, WHEEL_COUNT> m_suspensions;
            std::array<my::observer_ptr<Component::Wheel>, WHEEL_COUNT> m_wheels;

            // 操作入力と走行状態
            ControlInput m_controlInput;
            State::CarDriveState m_driveState;
            float m_driveForce;
            float m_wheelSteeringAngle;    // 内側前輪の操舵角 [rad]
            float m_steeringAngularSpeed;  // 操舵角の変化速度 [rad/s]

            // 発進補助
            bool m_launchAssistActive;
            float m_launchAssistElapsed;

            // 砂地へのタイヤ跡の記録
            my::observer_ptr<Component::DesertRenderer> m_pTrackSurface;
            bool m_beginTrackRun;

        private:
            [[nodiscard]] bool AreWheelsReady() const;

            [[nodiscard]] Data::SuspensionTuningProfile CollectTuning() const;

            void UpdateDriveForce(float deltaTime);
            void UpdateWheelSteering(float steeringInput, float deltaTime);

            void ApplyLaunchAssist(float deltaTime, float maxSpeed);

            void ReadControlInput();
            void ResetControls();
            void ResetVehiclePose();
        };
    }  // namespace Object
}  // namespace Game
