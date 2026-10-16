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
            explicit Car(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);
            ~Car();


            void Update() override;
            void FixedUpdate() override;

            void ApplyTuningProfile(const Data::SuspensionTuningProfile& profile);

            std::size_t CountGroundedWheels() const;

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
            // コンポーネント
            my::observer_ptr<Component::Rigidbody> m_pRigidbody;

            // 前右・後右・前左・後左。各SuspensionとWheelは同じ添字で対応する。
            std::array<my::observer_ptr<Component::Suspension>, WHEEL_COUNT> m_suspensions = {};
            std::array<my::observer_ptr<Component::Wheel>, WHEEL_COUNT> m_wheels           = {};

            ControlInput m_controlInput;
            State::CarDriveState m_driveState;

            // 駆動力の立ち上げは車側で管理する。
            float m_driveForce = 0.0f;

            // 前輪のステアリング角（ラジアン）
            float m_wheelSteeringAngle = 0.0f;

            bool m_launchAssistActive   = false;
            float m_launchAssistElapsed = 0.0f;

        private:

            [[nodiscard]] bool AreWheelsReady() const;

            [[nodiscard]] Data::SuspensionTuningProfile CollectTuning() const;

            void UpdateDriveForce(float deltaTime);
            void UpdateWheelSteering(float steeringInput, float deltaTime);

            void ApplyLaunchAssist(float deltaTime, float maxSpeed);
            void ApplyTurnAssist(float deltaTime);
            void ApplyLateralGrip();

            void ReadControlInput();
            void ResetControls();
            void ResetVehiclePose();
        };
    }  // namespace Object
}  // namespace Game
