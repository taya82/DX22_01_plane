#pragma once

#include <SimpleMath.h>
#include <array>
#include <cstddef>
#include <limits>
#include <memory>
#include <my/observer_ptr.h>

#include "GameObject.h"
#include "engine/common/TypeInfoMacro.h"
#include "engine/game/state/CarDriveState.h"

namespace Game
{
    namespace Component
    {
        class MeshRenderer;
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
            void LateUpdate() override;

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
            static constexpr std::size_t INVALID_NODE_INDEX = (std::numeric_limits<std::size_t>::max)();

        private:
            // コンポーネント
            my::observer_ptr<Component::MeshRenderer> m_pMeshRenderer;
            my::observer_ptr<Component::Rigidbody> m_pRigidbody;
            my::observer_ptr<Component::Suspension> m_pSuspension;
            std::array<my::observer_ptr<Wheel>, 4> m_wheels;
            std::array<DirectX::SimpleMath::Matrix, 4> m_wheelMeshToBody;

            // 各タイヤノードのインデックス
            std::array<std::size_t, 4> m_wheelNodeIndices = {
                INVALID_NODE_INDEX,
                INVALID_NODE_INDEX,
                INVALID_NODE_INDEX,
                INVALID_NODE_INDEX,
            };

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
            // タイヤノードのインデックスを取得する
            void InitializeWheelNodes();

            // 左右の旋回入力に合わせて前輪のステアリング角を更新する
            void UpdateWheelSteering(float steeringInput, float deltaTime);

            void ReadControlInput();
            void ResetControls();
            void ResetVehiclePose();
            void UpdateDriveForce(float deltaTime);
            void ApplyWheelForces(float deltaTime);
            void ApplyLaunchAssist(float deltaTime);
            void ApplyTurnAssist(float deltaTime);
            void ApplyLateralGrip();

            void OnEnable() override;
            void OnDisable() override;

            // 独立したタイヤの物理姿勢をモデル内のノードへ反映する
            void ApplyWheelTransforms();
        };
    }  // namespace Object
}  // namespace Game
