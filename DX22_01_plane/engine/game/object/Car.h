#pragma once

#include <SimpleMath.h>
#include <array>
#include <my/observer_ptr.h>
#include <optional>

#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/Data/SuspensionTuningProfile.h"
#include "Engine/Game/Math/CarSteering.h"
#include "Engine/Game/State/CarDriveState.h"
#include "ModelObject.h"

namespace Game
{
    namespace Component
    {
        class CarAudio;
        class CarDrive;
        class CarLight;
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
            static constexpr std::size_t WHEEL_COUNT = Math::CarSteering::WHEEL_COUNT;
            static constexpr DirectX::SimpleMath::Vector3 DEFAULT_START_POSITION {2000.0f, 20.0f, 2000.0f};

            // 直近の物理ステップでの車体の動き
            struct Motion
            {
                DirectX::SimpleMath::Vector3 velocityChange;  // 車体基準の速度変化（右・上・前が正）[m/s]
                float previousPlanarSpeed;                    // 変化前の平面速度 [m/s]
            };

        public:
            Car(Core::Layer layer,
                my::observer_ptr<Scene::GameScene> scene,
                const DirectX::SimpleMath::Vector3& startPosition = DEFAULT_START_POSITION,
                float startYaw                                    = 0.0f);

            void Update() override;
            void FixedUpdate() override;

            void ResetVehiclePose();
            void ResetVehiclePose(const DirectX::SimpleMath::Vector3& position, float yaw);

            void StartDrivingSounds();
            void FadeOutDrivingSounds(float seconds);
            static void MuteDrivingSounds();

            void ApplyTuningProfile(const Data::SuspensionTuningProfile& profile);

            [[nodiscard]] std::size_t CountGroundedWheels() const;
            [[nodiscard]] float CalculatePlanarSpeedMps() const;

            [[nodiscard]] virtual bool IsWheelSpinning() const
            {
                return false;
            }

        public:
            // --- ゲッター ---

            // 生成・復帰直後など、連続した2回の速度が揃うまでは空。
            [[nodiscard]] const std::optional<Motion>& GetMotion() const
            {
                return m_motion;
            }

            // カメラとメーターで共有する発進時の揺れ（右・上が正、最大振幅を1とする）。
            [[nodiscard]] const DirectX::SimpleMath::Vector2& GetLaunchShake() const
            {
                return m_launchShake.offset;
            }

            [[nodiscard]] virtual State::CarDriveState::State GetDriveState() const
            {
                return m_driveState.GetState();
            }

            [[nodiscard]] State::CarDriveState::Input GetDriveInput() const
            {
                return m_controlInput.drive;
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
            void UpdateDrivingSounds(float deltaTime, bool useLaunchDust);

        private:
            // 入力の意図を保持する。実際の走行状態はCarDriveStateが管理する。
            struct ControlInput
            {
                State::CarDriveState::Input drive = State::CarDriveState::Input::None;
                float steering                    = 0.0f;  // 左=-1、中央=0、右=1
            };

            // 発進・再加速時の揺れを描画フレームごとに更新する。
            struct LaunchShake
            {
                DirectX::SimpleMath::Vector2 offset;
                float groundSpeed      = 0.0f;  // 平滑化した水平速度 [m/s]
                float acceleration     = 0.0f;  // 水平速度の変化率 [m/s²]
                float elapsed          = 0.0f;  // 揺れ始めてからの経過時間 [秒]
                float strength         = 0.0f;  // 揺れの強さ（0～1）
                bool wasDrivingForward = false;
                bool initialized       = false;
            };

        private:
            DirectX::SimpleMath::Vector3 m_startPosition;
            float m_startYaw;

            // 車体と足回り。両配列の順序は前右・後右・前左・後左。
            my::observer_ptr<Component::Rigidbody> m_pRigidbody;
            std::array<my::observer_ptr<Component::Suspension>, WHEEL_COUNT> m_suspensions;
            std::array<my::observer_ptr<Component::Wheel>, WHEEL_COUNT> m_wheels;
            my::observer_ptr<Component::WheelVisual> m_pWheelVisual;

            // 固定更新の開始時点で記録した車体の速度とその変化
            std::optional<DirectX::SimpleMath::Vector3> m_previousVelocity;
            std::optional<Motion> m_motion;

            // 車両の演出
            LaunchShake m_launchShake;
            my::observer_ptr<Component::CarLight> m_pCarLight;
            my::observer_ptr<Component::CarAudio> m_pCarAudio;

            // 操作入力と走行状態
            bool m_controlsEnabled = true;
            ControlInput m_controlInput;
            State::CarDriveState m_driveState;
            my::observer_ptr<Component::CarDrive> m_pCarDrive;
            float m_wheelSteeringAngle;    // 物理用の内側前輪の操舵角 [rad]
            float m_steeringAngularSpeed;  // 操舵角の変化速度 [rad/s]

        private:
            void UpdateMotion(const DirectX::SimpleMath::Vector3& velocity);
            void ResetMotion();
            void UpdateLaunchShake(float dt);
            void UpdateWheelSteering(float steeringInput, float deltaTime);
            void UpdateTailLamps();

            void ReadControlInput();
            void ResetControls();
        };
    }  // namespace Object
}  // namespace Game
