#pragma once

#include <SimpleMath.h>
#include <array>
#include <cstddef>
#include <my/observer_ptr.h>

#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/Data/SuspensionTuningProfile.h"
#include "Engine/Game/Data/WheelIndex.h"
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

    namespace Data
    {
        struct CarParticleEffects;
    }

    namespace Object
    {
        /// <summary>
        /// 操作入力に応じて各輪の駆動力と操舵角を設定し、車体と足回りの物理更新をまとめる。
        /// </summary>
        class Car : public ModelObject
        {
            TYPE_INFO(Car, &ModelObject::s_typeInfo);

        public:
            static constexpr std::size_t WHEEL_COUNT = Data::WheelIndex::COUNT;
            static constexpr DirectX::SimpleMath::Vector3 DEFAULT_START_POSITION {2000.0f, 20.0f, 2000.0f};

            // 車輪とサスペンションはWheelIndexの順に並べる。
            using SuspensionArray = std::array<my::observer_ptr<Component::Suspension>, WHEEL_COUNT>;
            using WheelArray      = std::array<my::observer_ptr<Component::Wheel>, WHEEL_COUNT>;

        public:
            Car(Core::Layer layer,
                my::observer_ptr<Scene::GameScene> scene,
                const DirectX::SimpleMath::Vector3& startPosition = DEFAULT_START_POSITION,
                float startYaw                                    = 0.0f);

            void Update() override;
            void FixedUpdate() override;

            // --- 車両の再配置・調整 ---

            void ResetVehiclePose();
            void ResetVehiclePose(const DirectX::SimpleMath::Vector3& position, float yaw);

            void ApplyTuningProfile(const Data::SuspensionTuningProfile& profile);
            [[nodiscard]] bool ApplyParticleEffects(const Data::CarParticleEffects& effects);

            // --- 走行状態の確認 ---

            [[nodiscard]] std::size_t CountGroundedWheels() const;

            [[nodiscard]] float CalculatePlanarSpeedMps() const;

            [[nodiscard]] bool AreControlsEnabled() const;

        public:
            // --- ゲッター ---

            [[nodiscard]] virtual State::DriveState GetDriveState() const;

            [[nodiscard]] State::DriveInput GetDriveInput() const;

            [[nodiscard]] float GetWheelSteeringAngle() const;  // 物理用の内側前輪の操舵角 [rad]

            [[nodiscard]] Data::SuspensionTuningProfile GetTuningProfile() const;

            [[nodiscard]] const SuspensionArray& GetSuspensions() const
            {
                return m_suspensions;
            }

            [[nodiscard]] const WheelArray& GetWheels() const
            {
                return m_wheels;
            }

            // --- セッター ---

            void SetControlsEnabled(bool enabled);

        protected:
            void OnAwake() override;
            void OnDestroy() override;
            void OnDisable() override;
            void OnModelChanged() override;

            // --- 派生クラスと共通の物理更新 ---

            [[nodiscard]] bool AreWheelsReady() const;

            void FixedUpdateComponentsAndApplyAntiRoll();

        private:
            // 初期位置と向き
            DirectX::SimpleMath::Vector3 m_startPosition;
            float m_startYaw;  // [度]

            // 車体と足回り
            my::observer_ptr<Component::Rigidbody> m_pRigidbody;
            SuspensionArray m_suspensions;
            WheelArray m_wheels;

            // 操作入力と駆動・操舵
            my::observer_ptr<Component::CarController> m_pCarController;
            my::observer_ptr<Component::CarDrive> m_pCarDrive;

        private:
            // --- 初期化 ---

            void InitializeTransformAndRenderer();
            void InitializeBodyPhysics();
            void InitializeWheels();
            void InitializeEffects();

            // --- 物理更新 ---

            [[nodiscard]] bool CanUpdatePhysics() const;
            [[nodiscard]] State::DriveState UpdateDriveState(const DirectX::SimpleMath::Vector3& velocity, float forwardSpeed, float deltaTime);
            [[nodiscard]] float UpdateWheelCommands(State::DriveState state, float forwardSpeed, float deltaTime);
            void SimulateWheels(State::DriveState state, bool grounded, float speedLimit, float deltaTime);
            void ApplyAdditionalGravity();

            // --- リセット ---

            void NotifyVehicleReset();
            void ResetDriveAndSteering();
            void ResetWheelCommands();
        };
    }  // namespace Object
}  // namespace Game
