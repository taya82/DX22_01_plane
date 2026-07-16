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
    }  // namespace Component

    namespace Object
    {
        class Car : public GameObject
        {
            TYPE_INFO(Car, &GameObject::s_typeInfo);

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

            // 各タイヤノードのインデックス
            std::array<std::size_t, 4> m_wheelNodeIndices = {
                INVALID_NODE_INDEX,
                INVALID_NODE_INDEX,
                INVALID_NODE_INDEX,
                INVALID_NODE_INDEX,
            };

            // タイヤ上下動テスト用の経過時間
            float m_wheelTestTime = 0.0f;

            // タイヤの累積回転角（ラジアン）
            float m_wheelRotationAngle = 0.0f;

            // 前輪のステアリング角（ラジアン）
            float m_wheelSteeringAngle = 0.0f;

            // タイヤへ追加するサスペンションのローカル移動量
            float m_wheelSuspensionOffset = 0.0f;

            int m_state     = 0;
            int m_stopCount = 0;

            State m_moveState          = State::IDLE;
            LeftRightState m_turnState = LeftRightState::IDLE;

        private:
            // タイヤノードのインデックスを取得する
            void InitializeWheelNodes();

            // タイヤを上下させるテスト処理
            void UpdateWheelTest(float deltaTime);

            // 車体前方の移動速度に合わせてタイヤの回転角を更新する
            void UpdateWheelRotation(float deltaTime, float forwardSpeed);

            // 左右の旋回入力に合わせて前輪のステアリング角を更新する
            void UpdateWheelSteering(float deltaTime);

            // 回転、ステアリング、サスペンション移動を合成して各タイヤへ適用する
            void ApplyWheelTransforms();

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
        };
    }  // namespace Object
}  // namespace Game