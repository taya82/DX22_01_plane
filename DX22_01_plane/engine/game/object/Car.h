#pragma once

#include <SimpleMath.h>
#include <array>
#include <cstddef>
#include <limits>
#include <memory>
#include <my/observer_ptr.h>

#include "GameObject.h"
#include "engine/common/TypeInfoMacro.h"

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

            void SetState(int s)
            {
                m_state = s;
            }
            int GetState() const
            {
                return m_state;
            }

        private:
            enum class State
            {
                IDLE,
                FORWARD,
                BACKWARD,
            };
            enum class LeftRightState
            {
                IDLE,
                LEFT,
                RIGHT,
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

            // ブレーキ解除後も駆動力を急変させず、徐々に立ち上げる。
            float m_appliedDriveForce = 0.0f;

            int m_state     = 0;
            int m_stopCount = 0;

            State m_moveState          = State::IDLE;
            LeftRightState m_turnState = LeftRightState::IDLE;

        private:
            // タイヤノードのインデックスを取得する
            void InitializeWheelNodes();

            // 左右の旋回入力に合わせて前輪のステアリング角を更新する
            void UpdateWheelSteering(float deltaTime);

            void OnEnable() override;
            void OnDisable() override;

            // 独立したタイヤの物理姿勢をモデル内のノードへ反映する
            void ApplyWheelTransforms();
        };
    }  // namespace Object
}  // namespace Game
