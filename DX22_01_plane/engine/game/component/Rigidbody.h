#pragma once

#include <PxPhysicsAPI.h>
#include <SimpleMath.h>
#include <algorithm>
#include <my/observer_ptr.h>

#include "Component.h"
#include "RigidbodyConstraints.h"
#include "engine/common/TypeInfoMacro.h"
#include "engine/system/physics/IPhysicsResultReceiver.h"
#include "engine/system/physics/PhysXMathConversion.h"
#include "engine/system/physics/PhysicsActorHandle.h"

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
        class Rigidbody : public Component, public System::Physics::IPhysicsResultReceiver
        {
            TYPE_INFO(Rigidbody, &Component::s_typeInfo);

        public:
            Rigidbody();

            void Initialize() override;
            void Finalize() override;

            void AddForce(const DirectX::SimpleMath::Vector3& force, ForceMode mode = ForceMode::FORCE);
            void AddForceAtLocalPosition(const DirectX::SimpleMath::Vector3& force,
                                         const DirectX::SimpleMath::Vector3& localPosition,
                                         ForceMode mode = ForceMode::FORCE);

            void AddTorque(const DirectX::SimpleMath::Vector3& torque, ForceMode mode = ForceMode::FORCE);

            void AddConstraints(RigidbodyConstraints constraints);
            void RemoveConstraints(RigidbodyConstraints constraints);
            void ClearConstraints();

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
                return m_pxRigidDynamic ? System::Physics::ToVector3(m_pxRigidDynamic->getLinearVelocity())
                                        : DirectX::SimpleMath::Vector3::Zero;
            }

            [[nodiscard]] auto GetAngularVelocity() const -> DirectX::SimpleMath::Vector3
            {
                return m_pxRigidDynamic ? System::Physics::ToVector3(m_pxRigidDynamic->getAngularVelocity())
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
                return m_pxRigidDynamic ? System::Physics::ToVector3(physx::PxRigidBodyExt::getVelocityAtPos(
                                              *m_pxRigidDynamic,
                                              System::Physics::ToPxVec3(worldPosition)))
                                        : DirectX::SimpleMath::Vector3::Zero;
            }

            [[nodiscard]] auto GetMass() const -> float
            {
                return m_pxRigidDynamic ? m_pxRigidDynamic->getMass() : 0.0f;
            }

            [[nodiscard]] auto GetDrag() const -> float
            {
                return m_pxRigidDynamic ? m_pxRigidDynamic->getLinearDamping() : 0.0f;
            }

            [[nodiscard]] auto GetActorHandle() const -> System::Physics::PhysicsActorHandle
            {
                return System::Physics::PhysicsActorHandle(m_pxRigidDynamic);
            }

            [[nodiscard]] RigidbodyConstraints GetConstraints() const
            {
                return m_constraints;
            }

            // --- セッター ---

            void SetPose(const DirectX::SimpleMath::Vector3& position, const DirectX::SimpleMath::Quaternion& rotation)
            {
                ApplyPose(position, rotation);
            }

            void SetVelocity(const DirectX::SimpleMath::Vector3& velocity)
            {
                if (m_pxRigidDynamic)
                {
                    m_pxRigidDynamic->setLinearVelocity(System::Physics::ToPxVec3(velocity));
                }
            }

            void SetAngularVelocity(const DirectX::SimpleMath::Vector3& angularVelocity)
            {
                if (m_pxRigidDynamic)
                {
                    m_pxRigidDynamic->setAngularVelocity(System::Physics::ToPxVec3(angularVelocity));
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

            void SetConstraints(RigidbodyConstraints constraints)
            {
                if (m_constraints != constraints)
                {
                    m_constraints = constraints;
                    ApplyConstraints();
                }
            }

            void SetAngularDrag(float drag)
            {
                if (m_pxRigidDynamic)
                {
                    m_pxRigidDynamic->setAngularDamping((std::max)(drag, 0.0f));
                }
            }

            void SetMaxAngularVelocity(float speed)
            {
                if (m_pxRigidDynamic)
                {
                    m_pxRigidDynamic->setMaxAngularVelocity((std::max)(speed, 0.0f));
                }
            }

            void SetSolverIterations(unsigned int position, unsigned int velocity)
            {
                if (m_pxRigidDynamic)
                {
                    m_pxRigidDynamic->setSolverIterationCounts(std::clamp(position, 1u, 255u),
                                                               std::clamp(velocity, 1u, 255u));
                }
            }

            void SetUseSpeculativeCCD(bool enabled)
            {
                // 予測接触をジョイントと同じソルバーで解き、接続された軽い剛体の高速落下を扱う。
                if (m_pxRigidDynamic)
                {
                    m_pxRigidDynamic->setRigidBodyFlag(physx::PxRigidBodyFlag::eENABLE_SPECULATIVE_CCD, enabled);
                }
            }

        private:
            physx::PxRigidDynamic* m_pxRigidDynamic;
            physx::PxTransform m_kinematicTarget;
            bool m_hasKinematicTarget;
            RigidbodyConstraints m_constraints;

            // トランスフォーム
            my::observer_ptr<Transform> m_pTransform;

        private:
            void OnEnable() override;
            void OnDisable() override;

            void ApplyPose(const DirectX::SimpleMath::Vector3& position,
                           const DirectX::SimpleMath::Quaternion& rotation);
            void ApplyConstraints();
            void ApplyPhysicsResult() override;
        };
    }  // namespace Component
}  // namespace Game
