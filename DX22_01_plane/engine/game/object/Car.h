#pragma once

#include <SimpleMath.h>
#include <array>
#include <memory>
#include <my/observer_ptr.h>
#include <vector>

#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/Data/SuspensionTuningProfile.h"
#include "Engine/Game/State/CarDriveState.h"
#include "ModelObject.h"

namespace Graphics
{
    namespace Assets
    {
        class Material;
    }  // namespace Assets
}  // namespace Graphics

namespace Game
{
    namespace Component
    {
        class Rigidbody;
        class Suspension;
        class Wheel;
        class WheelVisual;
    }  // namespace Component

    namespace Object
    {
        class Car : public ModelObject
        {
            TYPE_INFO(Car, &ModelObject::s_typeInfo);

        public:
            static constexpr std::size_t WHEEL_COUNT = 4;
            static constexpr DirectX::SimpleMath::Vector3 DEFAULT_START_POSITION {2000.0f, 20.0f, 2000.0f};

        public:
            Car(Core::Layer layer,
                my::observer_ptr<Scene::GameScene> scene,
                const DirectX::SimpleMath::Vector3& startPosition = DEFAULT_START_POSITION,
                float startYaw                                    = 0.0f);

            void Update() override;
            void FixedUpdate() override;

            void ResetVehiclePose();

            void StartDrivingSounds();
            void FadeOutDrivingSounds(float seconds);
            static void MuteDrivingSounds();

            void ApplyTuningProfile(const Data::SuspensionTuningProfile& profile);

            std::size_t CountGroundedWheels() const;
            [[nodiscard]] float CalculatePlanarSpeedMps() const;

            [[nodiscard]] virtual bool IsWheelSpinning() const
            {
                return false;
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] virtual State::CarDriveState::State GetDriveState() const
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

            void SetControlsEnabled(bool enabled);

        protected:
            void OnAwake() override;
            void OnDestroy() override;
            void OnDisable() override;
            void OnModelChanged() override;

            [[nodiscard]] bool AreWheelsReady() const;
            void UpdateDrivingSounds(float deltaTime, bool useLaunchDust);

        private:
            // 入力の意図を保持する。実際の走行状態はCarDriveStateが管理する。
            struct ControlInput
            {
                State::CarDriveState::Input drive = State::CarDriveState::Input::None;
                float steering                    = 0.0f;  // 左=-1、中央=0、右=1
            };

        private:
            DirectX::SimpleMath::Vector3 m_startPosition;
            DirectX::SimpleMath::Quaternion m_startRotation;

            // 車体と足回り。両配列の順序は前右・後右・前左・後左。
            my::observer_ptr<Component::Rigidbody> m_pRigidbody;
            std::array<my::observer_ptr<Component::Suspension>, WHEEL_COUNT> m_suspensions;
            std::array<my::observer_ptr<Component::Wheel>, WHEEL_COUNT> m_wheels;
            my::observer_ptr<Component::WheelVisual> m_pWheelVisual;

            // 左右のテールランプで共用する点灯用マテリアル
            std::shared_ptr<Graphics::Assets::Material> m_tailLampMaterial;
            std::vector<std::size_t> m_tailLampNodeIndices;

            // 操作入力と走行状態
            bool m_controlsEnabled = true;
            ControlInput m_controlInput;
            State::CarDriveState m_driveState;
            float m_driveForce;
            float m_wheelSteeringAngle;    // 物理用の内側前輪の操舵角 [rad]
            float m_steeringAngularSpeed;  // 操舵角の変化速度 [rad/s]
            float m_visualSteeringAngle;   // 描画用の内側前輪の操舵角 [rad]

            // 発進補助
            bool m_launchAssistActive;
            float m_launchAssistElapsed;

            // 走行音
            bool m_drivingSoundsActive  = false;
            float m_engineSpeedRatio    = 0.0f;
            float m_launchSoundCooldown = 0.0f;

        private:
            [[nodiscard]] Data::SuspensionTuningProfile CollectTuning() const;

            void UpdateDriveForce(float deltaTime);
            void UpdateWheelSteering(float steeringInput, float deltaTime);
            void UpdateVisualSteering(float forwardSpeed, bool grounded, float deltaTime);
            void UpdateTailLamps();
            void ResetDrivingSounds();

            [[nodiscard]] float CalculateLaunchAssistAcceleration(float deltaTime, float maxSpeed);

            void ReadControlInput();
            void ResetControls();
        };
    }  // namespace Object
}  // namespace Game
