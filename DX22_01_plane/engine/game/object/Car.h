#pragma once

#include <SimpleMath.h>
#include <array>
#include <my/observer_ptr.h>

#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/Data/SuspensionTuningProfile.h"
#include "Engine/Game/Math/CarSteering.h"
#include "Engine/Game/State/CarDriveTypes.h"
#include "ModelObject.h"

namespace Game
{
    namespace Component
    {
        class CarController;
        class CarDrive;
        class Rigidbody;
        class Suspension;
        class Wheel;
    }  // namespace Component

    namespace Object
    {
        class Car : public ModelObject
        {
            TYPE_INFO(Car, &ModelObject::s_typeInfo);

        public:
            static constexpr std::size_t WHEEL_COUNT = Math::CarSteering::WHEEL_COUNT;
            static constexpr DirectX::SimpleMath::Vector3 DEFAULT_START_POSITION {2000.0f, 20.0f, 2000.0f};

        public:
            Car(Core::Layer layer,
                my::observer_ptr<Scene::GameScene> scene,
                const DirectX::SimpleMath::Vector3& startPosition = DEFAULT_START_POSITION,
                float startYaw                                    = 0.0f);

            void Update() override;
            void FixedUpdate() override;

            void ResetVehiclePose();
            void ResetVehiclePose(const DirectX::SimpleMath::Vector3& position, float yaw);

            void ApplyTuningProfile(const Data::SuspensionTuningProfile& profile);

            [[nodiscard]] std::size_t CountGroundedWheels() const;
            [[nodiscard]] float CalculatePlanarSpeedMps() const;

            [[nodiscard]] virtual bool IsWheelSpinning() const
            {
                return false;
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] bool AreControlsEnabled() const;
            [[nodiscard]] virtual State::DriveState GetDriveState() const;
            [[nodiscard]] State::DriveInput GetDriveInput() const;

            [[nodiscard]] float GetWheelSteeringAngle() const
            {
                return m_wheelSteeringAngle;
            }

            [[nodiscard]] const std::array<my::observer_ptr<Component::Suspension>, WHEEL_COUNT>& GetSuspensions() const
            {
                return m_suspensions;
            }

            [[nodiscard]] const std::array<my::observer_ptr<Component::Wheel>, WHEEL_COUNT>& GetWheels() const
            {
                return m_wheels;
            }

            [[nodiscard]] Data::SuspensionTuningProfile GetTuningProfile() const;

            // --- セッター ---

            void SetControlsEnabled(bool enabled);

        protected:
            void OnAwake() override;
            void OnDestroy() override;
            void OnDisable() override;
            void OnModelChanged() override;

            [[nodiscard]] bool AreWheelsReady() const;
            void FixedUpdateComponentsAndApplyAntiRoll();

        private:
            DirectX::SimpleMath::Vector3 m_startPosition;
            float m_startYaw;

            // 車体と足回り。両配列の順序は前右・後右・前左・後左。
            my::observer_ptr<Component::Rigidbody> m_pRigidbody;
            std::array<my::observer_ptr<Component::Suspension>, WHEEL_COUNT> m_suspensions;
            std::array<my::observer_ptr<Component::Wheel>, WHEEL_COUNT> m_wheels;

            // 操作入力と駆動・操舵
            my::observer_ptr<Component::CarController> m_pCarController;
            my::observer_ptr<Component::CarDrive> m_pCarDrive;
            float m_wheelSteeringAngle;    // 物理用の内側前輪の操舵角 [rad]
            float m_steeringAngularSpeed;  // 操舵角の変化速度 [rad/s]

        private:
            void UpdateWheelSteering(float steeringInput, float deltaTime);
            void ResetDriveAndSteering();
        };
    }  // namespace Object
}  // namespace Game
