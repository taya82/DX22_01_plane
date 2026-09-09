#pragma once

#include <SimpleMath.h>
#include <array>
#include <cstddef>
#include <limits>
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
        class WheelCollider;
    }  // namespace Component

    namespace Object
    {
        class Car : public GameObject
        {
            TYPE_INFO(Car, &GameObject::s_typeInfo);

        public:
            explicit Car(Core::Layer layer);
            ~Car();

            void Initialize() override;
            void Finalize() override;

            void Update() override;
            void FixedUpdate() override;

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
            std::array<my::observer_ptr<Component::WheelCollider>, 4> m_wheelColliders = {};
            std::array<DirectX::SimpleMath::Vector3, 4> m_wheelRestOffsets             = {};

            // 各タイヤノードのインデックス
            std::array<std::size_t, 4> m_wheelNodeIndices = {
                INVALID_NODE_INDEX,
                INVALID_NODE_INDEX,
                INVALID_NODE_INDEX,
                INVALID_NODE_INDEX,
            };

            // タイヤの累積回転角（ラジアン）
            float m_wheelRotationAngle = 0.0f;

            // 前輪のステアリング角（ラジアン）
            float m_wheelSteeringAngle = 0.0f;

            // 各タイヤへ追加するサスペンションのローカル移動量
            std::array<float, 4> m_wheelSuspensionOffsets = {};

            int m_state     = 0;
            int m_stopCount = 0;

            State m_moveState          = State::IDLE;
            LeftRightState m_turnState = LeftRightState::IDLE;

        private:
            // タイヤノードのインデックスを取得する
            void InitializeWheelNodes();

            // 車体前方の移動速度に合わせてタイヤの回転角を更新する
            void UpdateWheelRotation(float deltaTime, float forwardSpeed);

            // 左右の旋回入力に合わせて前輪のステアリング角を更新する
            void UpdateWheelSteering(float deltaTime);

            // 無入力で接地しているときの微速な前後移動を止める
            void ApplyIdleAutoHold(float deltaTime);

            // 回転、ステアリング、サスペンション移動を合成して各タイヤへ適用する
            void ApplyWheelTransforms();
        };
    }  // namespace Object
}  // namespace Game
