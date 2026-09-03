#pragma once

#include <PxPhysicsAPI.h>
#include <SimpleMath.h>
#include <algorithm>
#include <my/observer_ptr.h>

#include "Component.h"
#include "RigidbodyConstraints.h"
#include "engine/common/TypeInfoMacro.h"
#include "engine/game/physics/IPhysicsResultReceiver.h"
#include "engine/game/physics/PhysXMathConversion.h"
#include "engine/game/physics/PhysicsActorHandle.h"

namespace Game
{
    namespace Component
    {
        class Transform;

        enum class ForceMode
        {
            FORCE,            // 継続的な力 (質量を考慮する)
            IMPULSE,          // 瞬発的な力 (質量を考慮する)
            VELOCITY_CHANGE,  // 質量無視の瞬発的な速度変更
            ACCELERATION,     // 質量無視の継続的な加速
        };

        /// <summary>
        /// 物理挙動を付与するコンポーネント
        /// パラメータは保持せず、すべてPhysX側(PxRigidDynamic)を正として扱う
        /// 摩擦・反発係数は接触面(Collider)の性質のため、ここでは持たない
        /// </summary>
        class Rigidbody : public Component, public Physics::IPhysicsResultReceiver
        {
            TYPE_INFO(Rigidbody, &Component::s_typeInfo);

        public:
            void Initialize() override;
            void Finalize() override;

            void AddForce(const DirectX::SimpleMath::Vector3& force, ForceMode mode = ForceMode::FORCE);
            void AddForceAtLocalPosition(const DirectX::SimpleMath::Vector3& force,
                                         const DirectX::SimpleMath::Vector3& localPosition,
                                         ForceMode mode = ForceMode::FORCE);

            void AddTorque(const DirectX::SimpleMath::Vector3& torque, ForceMode mode = ForceMode::FORCE);

            void AddConstraint(RigidbodyConstraints flag);
            void RemoveConstraint(RigidbodyConstraints flag);

            // 現在の質量を維持したまま、アタッチされている全Shapeの形状から慣性テンソルを再計算する
            void RefreshMassAndInertia();

            void MovePosition(const DirectX::SimpleMath::Vector3& position);
            void MoveRotation(const DirectX::SimpleMath::Quaternion& rotation);

            // 指定したShapeをRigidbodyにアタッチする
            [[nodiscard]] bool AttachShape(physx::PxShape& shape);

            /// <summary>
            /// キネマティックかどうかを判定する
            /// </summary>
            /// <returns>キネマティックかどうか</returns>
            [[nodiscard]] bool IsKinematic() const
            {
                return m_pxRigidDynamic ? static_cast<bool>(m_pxRigidDynamic->getRigidBodyFlags()
                                                            & physx::PxRigidBodyFlag::eKINEMATIC)
                                        : false;
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetVelocity() const -> DirectX::SimpleMath::Vector3
            {
                return m_pxRigidDynamic ? Physics::ToVector3(m_pxRigidDynamic->getLinearVelocity())
                                        : DirectX::SimpleMath::Vector3::Zero;
            }

            [[nodiscard]] auto GetAngularVelocity() const -> DirectX::SimpleMath::Vector3
            {
                return m_pxRigidDynamic ? Physics::ToVector3(m_pxRigidDynamic->getAngularVelocity())
                                        : DirectX::SimpleMath::Vector3::Zero;
            }

            [[nodiscard]] auto GetHorizontalVelocity() const -> DirectX::SimpleMath::Vector3
            {
                DirectX::SimpleMath::Vector3 v = GetVelocity();
                return DirectX::SimpleMath::Vector3(v.x, 0.0f, v.z);  // Y成分（上下）だけを 0.0f にして返す
            }

            [[nodiscard]] auto GetVelocityAtPosition(const DirectX::SimpleMath::Vector3& worldPosition) const
                -> DirectX::SimpleMath::Vector3
            {
                if (!m_pxRigidDynamic)
                {
                    return DirectX::SimpleMath::Vector3::Zero;
                }

                return Physics::ToVector3(
                    physx::PxRigidBodyExt::getVelocityAtPos(*m_pxRigidDynamic, Physics::ToPxVec3(worldPosition)));
            }

            [[nodiscard]] auto GetMass() const -> float
            {
                return m_pxRigidDynamic ? m_pxRigidDynamic->getMass() : 0.0f;
            }

            [[nodiscard]] auto GetDrag() const -> float
            {
                return m_pxRigidDynamic ? m_pxRigidDynamic->getLinearDamping() : 0.0f;
            }

            [[nodiscard]] auto GetConstraints() const -> RigidbodyConstraints
            {
                return m_pxRigidDynamic ? FromPxLockFlags(m_pxRigidDynamic->getRigidDynamicLockFlags())
                                        : RigidbodyConstraints::None;
            }

            [[nodiscard]] auto GetActorHandle() const -> Physics::PhysicsActorHandle
            {
                return Physics::PhysicsActorHandle(m_pxRigidDynamic);
            }

            // --- セッター ---

            void SetPosition(const DirectX::SimpleMath::Vector3& position);

            void SetRotation(const DirectX::SimpleMath::Quaternion& rotation);

            void SetVelocity(const DirectX::SimpleMath::Vector3& velocity)
            {
                if (m_pxRigidDynamic)
                {
                    m_pxRigidDynamic->setLinearVelocity(Physics::ToPxVec3(velocity));
                }
            }

            void SetAngularVelocity(const DirectX::SimpleMath::Vector3& angularVelocity)
            {
                if (m_pxRigidDynamic)
                {
                    m_pxRigidDynamic->setAngularVelocity(Physics::ToPxVec3(angularVelocity));
                }
            }

            void SetUseGravity(bool use)
            {
                if (m_pxRigidDynamic)
                {
                    m_pxRigidDynamic->setActorFlag(physx::PxActorFlag::eDISABLE_GRAVITY, !use);
                }
            }

            void SetMass(float mass)
            {
                if (m_pxRigidDynamic)
                {
                    // 質量を設定すると同時に、現在アタッチされている形状から慣性テンソルを再計算する
                    physx::PxRigidBodyExt::setMassAndUpdateInertia(*m_pxRigidDynamic, std::max(mass, 0.0001f));
                }
            }

            void SetDrag(float drag)
            {
                if (m_pxRigidDynamic)
                {
                    m_pxRigidDynamic->setLinearDamping(std::max(drag, 0.0f));
                }
            }

            void SetConstraints(RigidbodyConstraints constraints)
            {
                if (m_pxRigidDynamic)
                {
                    m_pxRigidDynamic->setRigidDynamicLockFlags(ToPxLockFlags(constraints));
                }
            }

            void SetKinematic(bool isKinematic)
            {
                if (m_pxRigidDynamic)
                {
                    m_pxRigidDynamic->setRigidBodyFlag(physx::PxRigidBodyFlag::eKINEMATIC, isKinematic);
                    if (!isKinematic)
                    {
                        m_hasKinematicTarget = false;
                    }
                }
            }

        private:
            physx::PxRigidDynamic* m_pxRigidDynamic = nullptr;
            physx::PxTransform m_kinematicTarget;
            bool m_hasKinematicTarget = false;

            // トランスフォーム
            my::observer_ptr<Transform> m_pTransform;

        private:
            void OnEnable() override;
            void OnDisable() override;

            void ApplyPhysicsResult() override;

            static physx::PxForceMode::Enum ToPxForceMode(ForceMode mode);
            static physx::PxRigidDynamicLockFlags ToPxLockFlags(RigidbodyConstraints constraints);
            static RigidbodyConstraints FromPxLockFlags(physx::PxRigidDynamicLockFlags flags);
        };
    }  // namespace Component
}  // namespace Game
