#pragma once

#include <SimpleMath.h>
#include <my/observer_ptr.h>

#include "GameObject.h"
#include "common/TypeInfoMacro.h"

namespace Game
{
    namespace Component
    {
        class MeshRenderer;
        class Rigidbody;
    }  // namespace Component

    namespace Object
    {
        class GolfBall : public GameObject
        {
            TYPE_INFO(GolfBall, &GameObject::s_typeInfo);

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
            // コンポーネント
            my::observer_ptr<Component::MeshRenderer> m_pMeshRenderer;
            my::observer_ptr<Component::Rigidbody> m_pRigidbody;

            int m_state     = 0;
            int m_stopCount = 0;

            State m_moveState          = State::IDLE;
            LeftRightState m_turnState = LeftRightState::IDLE;

        public:
            explicit GolfBall(Core::Layer layer);
            ~GolfBall();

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
        };
    }  // namespace Object
}  // namespace Game