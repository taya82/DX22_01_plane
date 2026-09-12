#pragma once

#include <array>
#include <my/observer_ptr.h>

#include "GameObject.h"
#include "engine/common/TypeInfoMacro.h"
#include "engine/game/state/CarDriveState.h"

namespace Game
{
    namespace Component
    {
        class Rigidbody;
        class Suspension;
    }  // namespace Component

    namespace Object
    {
        class Wheel;

        class Car : public GameObject
        {
            TYPE_INFO(Car, &GameObject::s_typeInfo);

        public:
            explicit Car(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);
            ~Car();

            void Initialize() override;
            void Finalize() override;

            void Update() override;
            void FixedUpdate() override;

            [[nodiscard]] State::CarDriveState::State GetDriveState() const
            {
                return m_driveState.GetState();
            }

        private:
            // 入力の意図を保持する。実際の走行状態はCarDriveStateが管理する。
            struct ControlInput
            {
                State::CarDriveState::Input drive = State::CarDriveState::Input::None;
                float steering                  = 0.0f;  // 左=-1、中央=0、右=1
            };

        private:
            // コンポーネント
            my::observer_ptr<Component::Rigidbody> m_pRigidbody;
            my::observer_ptr<Component::Suspension> m_pSuspension;
            std::array<my::observer_ptr<Wheel>, 4> m_wheels;

            // 前輪のステアリング角（ラジアン）
            float m_wheelSteeringAngle = 0.0f;

            ControlInput m_controlInput;
            State::CarDriveState m_driveState;

            // 駆動力の立ち上げは車側で管理する。
            float m_driveForce = 0.0f;

            // 発進補助は終了速度に達するまでの一回の発進に限定する。
            bool m_launchAssistActive = false;
            float m_launchAssistElapsed = 0.0f;

        private:
            void ApplyWheelForces(float deltaTime);
            void ApplyLaunchAssist(float deltaTime);
            void ApplyTurnAssist(float deltaTime);
            void ApplyLateralGrip();

            void UpdateDriveForce(float deltaTime);
            void UpdateWheelSteering(float steeringInput, float deltaTime);

            void ReadControlInput();
            void ResetControls();
            void ResetVehiclePose();

            void OnEnable() override;
            void OnDisable() override;
        };
    }  // namespace Object
}  // namespace Game
