//インクルード=================================================
#include "Wheel.h"

#include <algorithm>
#include <cmath>

#include "engine/game/component/Rigidbody.h"
#include "engine/game/component/Transform.h"
#include "engine/game/component/WheelCollider.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="layer">レイヤー</param>
        /// <param name="scene">所属しているシーン</param>
        Wheel::Wheel(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            GameObject(layer, scene)
        {}

        /// <summary>
        /// コンポーネントの追加と初期化
        /// </summary>
        void Wheel::Initialize()
        {
            GameObject::Initialize();

            m_pRigidbody = AddComponent<Component::Rigidbody>();
            m_pCollider  = AddComponent<Component::WheelCollider>();

            m_pRigidbody->SetMass(8.0f);
            m_pRigidbody->SetDrag(0.0f);
            m_pRigidbody->SetAngularDrag(0.05f);
            m_pRigidbody->SetMaxAngularVelocity(100.0f);
            m_pRigidbody->SetSolverIterations(32, 8);
            m_pRigidbody->SetUseSpeculativeCCD(true);

            m_pCollider->SetStaticFriction(0.8f);
            m_pCollider->SetDynamicFriction(0.7f);
            m_pCollider->SetRestitution(0.0f);
        }

        /// <summary>
        /// 終了処理
        /// </summary>
        void Wheel::Finalize()
        {
            GameObject::Finalize();
            m_pCollider.reset();
            m_pRigidbody.reset();
        }

        /// <summary>
        /// Wheelにトルクを与える
        /// </summary>
        /// <param name="force">当たる力量</param>
        /// <param name="maxSpeed">最大速度</param>
        void Wheel::ApplyDriveForce(float force, float maxSpeed)
        {
            if (!m_pRigidbody || !m_pCollider || !m_pTransform)
            {
                return;
            }

            if (!IsActive() || !m_pRigidbody->IsActiveInHierarchy() || m_pRigidbody->IsKinematic())
            {
                return;
            }

            if (!std::isfinite(force) || !std::isfinite(maxSpeed) || force == 0.0f || maxSpeed <= 0.0f)
            {
                return;
            }

            const auto axle    = m_pTransform->GetRight();
            const float radius = m_pCollider->GetRadius();

            // 車輪の角速度を、駆動方向に対するタイヤ外周の速度へ変換する。
            const float driveDirection = force > 0.0f ? 1.0f : -1.0f;
            const float angularSpeed   = m_pRigidbody->GetAngularVelocity().Dot(axle);
            const float wheelSpeed     = angularSpeed * radius * driveDirection;

            // maxSpeedからトルクを下げ始め、maxSpeed + fadeRangeでゼロにする。
            const float fadeRange   = (std::min)(1.0f, maxSpeed);
            const float fadeEnd     = maxSpeed + fadeRange;
            const float torqueRatio = std::clamp((fadeEnd - wheelSpeed) / fadeRange, 0.0f, 1.0f);

            // 駆動力を車軸まわりのトルクへ変換する。
            const auto torque = axle * (force * radius * torqueRatio);
            m_pRigidbody->AddTorque(torque);
        }

        /// <summary>
        /// 車輪の回転と逆向きに制動トルクを加える
        /// </summary>
        /// <param name="force">制動力</param>
        /// <param name="deltaTime">時間の経過</param>
        /// <param name="bodyAngularVelocity">車体の角速度</param>
        void Wheel::ApplyBrakeForce(float force,
                                    float deltaTime,
                                    const DirectX::SimpleMath::Vector3& bodyAngularVelocity)
        {
            if (!m_pRigidbody || !m_pCollider || !m_pTransform || !IsActive() || !m_pRigidbody->IsActiveInHierarchy()
                || m_pRigidbody->IsKinematic())
            {
                return;
            }
            if (!std::isfinite(force) || !std::isfinite(deltaTime) || force <= 0.0f || deltaTime <= 0.0f)
            {
                return;
            }

            const auto axle          = m_pTransform->GetRight();
            const float angularSpeed = (m_pRigidbody->GetAngularVelocity() - bodyAngularVelocity).Dot(axle);
            if (!std::isfinite(angularSpeed) || angularSpeed == 0.0f)
            {
                return;
            }

            const float radius = m_pCollider->GetRadius();
            // WheelColliderの円柱（margin=0）の車軸まわりの慣性 I = m*r^2/2。
            const float axleInertia = 0.5f * m_pRigidbody->GetMass() * radius * radius;
            // 1物理ステップで回転を止める量を上限にし、低速時の逆回転を防ぐ。
            const float stopTorque  = std::abs(angularSpeed) * axleInertia / deltaTime;
            const float brakeTorque = (std::min)(force * radius, stopTorque);
            m_pRigidbody->AddTorque(axle * -std::copysign(brakeTorque, angularSpeed));
        }
    }  // namespace Object
}  // namespace Game
