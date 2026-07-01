#pragma once

#include <PxPhysicsAPI.h>
#include <SimpleMath.h>
#include <algorithm>
#include <my/observer_ptr.h>
#include <my/type_info.h>

#include "Component.h"
#include "RigidbodyConstraints.h"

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
        class Rigidbody : public Component
        {
        private:
            physx::PxRigidDynamic* m_pxRigidDynamic = nullptr;

            // トランスフォーム
            my::observer_ptr<Transform> m_pTransform;

        private:
            static physx::PxRigidDynamicLockFlags ToPxLockFlags(RigidbodyConstraints constraints);
            static RigidbodyConstraints FromPxLockFlags(physx::PxRigidDynamicLockFlags flags);

        public:
            // クラスごとの型情報
            static inline const my::type_info s_typeInfo {&Component::s_typeInfo};

        public:
            void Initialize() override;
            void Finalize() override;
            void Update() override;

            void AddForce(const DirectX::SimpleMath::Vector3& force, ForceMode mode = ForceMode::FORCE);
            void AddTorque(const DirectX::SimpleMath::Vector3& torque, ForceMode mode = ForceMode::FORCE);

            /// <summary>
            /// 指定したフラグを追加する
            /// </summary>
            /// <param name="flag">追加する制約のフラグ</param>
            void AddConstraint(RigidbodyConstraints flag)
            {
                if (m_pxRigidDynamic)
                {
                    m_pxRigidDynamic->setRigidDynamicLockFlags(m_pxRigidDynamic->getRigidDynamicLockFlags()
                                                               | ToPxLockFlags(flag));
                }
            }

            /// <summary>
            /// 指定したフラグを解除する
            /// </summary>
            /// <param name="flag">解除する制約のフラグ</param>
            void RemoveConstraint(RigidbodyConstraints flag)
            {
                if (m_pxRigidDynamic)
                {
                    m_pxRigidDynamic->setRigidDynamicLockFlags(m_pxRigidDynamic->getRigidDynamicLockFlags()
                                                               & ~ToPxLockFlags(flag));
                }
            }

            /// <summary>
            /// 指定した軸方向の位置が凍結されているかどうかを判定する
            /// </summary>
            /// <param name="axis">判定する軸方向のフラグ</param>
            /// <returns>凍結されている場合は true、それ以外の場合は false</returns>
            [[nodiscard]] bool IsFrozenPosition(RigidbodyConstraints axis) const
            {
                return HasConstraint(constraints(), axis);
            }

            /// <summary>
            /// 指定した軸方向の回転が凍結されているかどうかを判定する
            /// </summary>
            /// <param name="axis">判定する軸方向のフラグ</param>
            /// <returns>凍結されている場合は true、それ以外の場合は false</returns>
            [[nodiscard]] bool IsFrozenRotation(RigidbodyConstraints axis) const
            {
                return HasConstraint(constraints(), axis);
            }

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

            /// <summary>
            /// 現在の質量を維持したまま、アタッチされている全Shapeの形状から慣性テンソルを再計算する
            /// </summary>
            void RefreshMassAndInertia()
            {
                if (m_pxRigidDynamic)
                {
                    physx::PxRigidBodyExt::setMassAndUpdateInertia(*m_pxRigidDynamic, m_pxRigidDynamic->getMass());
                }
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] auto typeInfo() const -> const my::type_info& override
            {
                return Rigidbody::s_typeInfo;
            }

            [[nodiscard]] auto velocity() const -> DirectX::SimpleMath::Vector3
            {
                if (!m_pxRigidDynamic)
                {
                    return DirectX::SimpleMath::Vector3::Zero;
                }
                physx::PxVec3 v = m_pxRigidDynamic->getLinearVelocity();
                return DirectX::SimpleMath::Vector3(v.x, v.y, v.z);
            }

            [[nodiscard]] auto angularVelocity() const -> DirectX::SimpleMath::Vector3
            {
                if (!m_pxRigidDynamic)
                {
                    return DirectX::SimpleMath::Vector3::Zero;
                }
                physx::PxVec3 w = m_pxRigidDynamic->getAngularVelocity();
                return DirectX::SimpleMath::Vector3(w.x, w.y, w.z);
            }

            [[nodiscard]] auto horizontalVelocity() const -> DirectX::SimpleMath::Vector3
            {
                DirectX::SimpleMath::Vector3 v = velocity();
                return DirectX::SimpleMath::Vector3(v.x, 0.0f, v.z);  // Y成分（上下）だけを 0.0f にして返す
            }

            [[nodiscard]] auto mass() const -> float
            {
                return m_pxRigidDynamic ? m_pxRigidDynamic->getMass() : 0.0f;
            }

            [[nodiscard]] auto drag() const -> float
            {
                return m_pxRigidDynamic ? m_pxRigidDynamic->getLinearDamping() : 0.0f;
            }

            [[nodiscard]] auto constraints() const -> RigidbodyConstraints
            {
                return m_pxRigidDynamic ? FromPxLockFlags(m_pxRigidDynamic->getRigidDynamicLockFlags())
                                        : RigidbodyConstraints::None;
            }

            [[nodiscard]] auto pxRigidDynamic() const -> physx::PxRigidDynamic*
            {
                return m_pxRigidDynamic;
            }

            // --- セッター ---

            void SetVelocity(const DirectX::SimpleMath::Vector3& velocity)
            {
                if (m_pxRigidDynamic)
                {
                    m_pxRigidDynamic->setLinearVelocity(physx::PxVec3(velocity.x, velocity.y, velocity.z));
                }
            }

            void SetAngularVelocity(const DirectX::SimpleMath::Vector3& angularVelocity)
            {
                if (m_pxRigidDynamic)
                {
                    m_pxRigidDynamic->setAngularVelocity(
                        physx::PxVec3(angularVelocity.x, angularVelocity.y, angularVelocity.z));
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
                }
            }
        };
    }  // namespace Component
}  // namespace Game