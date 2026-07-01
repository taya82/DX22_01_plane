//インクルード=================================================
#include "Rigidbody.h"

#include "Transform.h"
#include "game/object/GameObject.h"

//API
#include "api/PhysicsManagerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// Rigidbodyの初期化
        /// PxRigidDynamicをデフォルト値で生成する。
        /// </summary>
        void Rigidbody::Initialize()
        {
            if (!m_owner)
            {
                return;
            }
            m_pTransform = m_owner->transform();

            // PhysicsManager から PhysX のコア機能を取得
            auto physics = API::Physics().physics();
            auto scene   = API::Physics().scene();

            if (!physics || !scene)
            {
                return;
            }

            // Transform の初期座標と回転を PhysX 用の PxTransform に変換
            DSMath::Vector3 pos    = m_pTransform->position();
            DSMath::Quaternion rot = m_pTransform->rotationQuaternion();

            physx::PxTransform pxPose(physx::PxVec3(pos.x, pos.y, pos.z), physx::PxQuat(rot.x, rot.y, rot.z, rot.w));

            // 動的アクター（剛体）を作成（質量・減衰・重力・キネマティックはPhysXのデフォルト値のまま）
            m_pxRigidDynamic = physics->createRigidDynamic(pxPose);

            // 物理シーンにアクターを追加
            scene->addActor(*m_pxRigidDynamic);
        }

        /// <summary>
        /// Rigidbodyの終了処理
        /// </summary>
        void Rigidbody::Finalize()
        {
            // オブジェクト破棄時にシーンからアクターを取り除く
            if (m_pxRigidDynamic)
            {
                if (auto scene = API::Physics().scene())
                {
                    scene->removeActor(*m_pxRigidDynamic);
                }
                m_pxRigidDynamic->release();
                m_pxRigidDynamic = nullptr;
            }
        }

        /// <summary>
        /// 物理演算の結果を Transform に同期する
        /// </summary>
        void Rigidbody::Update()
        {
            // 毎フレームの物理計算（重力、衝突解決、速度減衰）はすべてPhysXが行うため、
            // ここでは「計算結果を Transform に書き戻す（同期する）」だけを行います。

            if (m_pxRigidDynamic && m_pTransform)
            {
                physx::PxTransform pxPose = m_pxRigidDynamic->getGlobalPose();

                // 位置の同期
                m_pTransform->SetPosition(DSMath::Vector3(pxPose.p.x, pxPose.p.y, pxPose.p.z));
                // 回転の同期
                m_pTransform->SetRotation(DSMath::Quaternion(pxPose.q.x, pxPose.q.y, pxPose.q.z, pxPose.q.w));
            }
        }

        /// <summary>
        /// 力を与える
        /// </summary>
        /// <param name="force">与える力量</param>
        /// <param name="mode">力の与え方の種類</param>
        void Rigidbody::AddForce(const DSMath::Vector3& force, ForceMode mode)
        {
            if (!m_pxRigidDynamic)
            {
                return;
            }

            physx::PxForceMode::Enum pxMode = physx::PxForceMode::eFORCE;
            switch (mode)
            {
                case ForceMode::FORCE:
                    pxMode = physx::PxForceMode::eFORCE;
                    break;
                case ForceMode::IMPULSE:
                    pxMode = physx::PxForceMode::eIMPULSE;
                    break;
                case ForceMode::VELOCITY_CHANGE:
                    pxMode = physx::PxForceMode::eVELOCITY_CHANGE;
                    break;
                case ForceMode::ACCELERATION:
                    pxMode = physx::PxForceMode::eACCELERATION;
                    break;
            }

            m_pxRigidDynamic->addForce(physx::PxVec3(force.x, force.y, force.z), pxMode);
        }

        /// <summary>
        /// 回転の力を与える
        /// </summary>
        /// <param name="torque">与える回転力</param>
        /// <param name="mode">力の与え方の種類</param>
        void Rigidbody::AddTorque(const DSMath::Vector3& torque, ForceMode mode)
        {
            if (!m_pxRigidDynamic)
            {
                return;
            }

            physx::PxForceMode::Enum pxMode = physx::PxForceMode::eFORCE;
            switch (mode)
            {
                case ForceMode::FORCE:
                    pxMode = physx::PxForceMode::eFORCE;
                    break;
                case ForceMode::IMPULSE:
                    pxMode = physx::PxForceMode::eIMPULSE;
                    break;
                case ForceMode::VELOCITY_CHANGE:
                    pxMode = physx::PxForceMode::eVELOCITY_CHANGE;
                    break;
                case ForceMode::ACCELERATION:
                    pxMode = physx::PxForceMode::eACCELERATION;
                    break;
            }

            m_pxRigidDynamic->addTorque(physx::PxVec3(torque.x, torque.y, torque.z), pxMode);
        }
        
        /// <summary>
        /// Game側の Constraints を PhysX の PxRigidDynamicLockFlags に変換する
        /// </summary>
        /// <param name="constraints">変換するConstraints</param>
        /// <returns>対応するPxRigidDynamicLockFlags</returns>
        physx::PxRigidDynamicLockFlags Rigidbody::ToPxLockFlags(RigidbodyConstraints constraints)
        {
            physx::PxRigidDynamicLockFlags flags;
            if (HasConstraint(constraints, RigidbodyConstraints::FreezePositionX))
            {
                flags |= physx::PxRigidDynamicLockFlag::eLOCK_LINEAR_X;
            }
            if (HasConstraint(constraints, RigidbodyConstraints::FreezePositionY))
            {
                flags |= physx::PxRigidDynamicLockFlag::eLOCK_LINEAR_Y;
            }
            if (HasConstraint(constraints, RigidbodyConstraints::FreezePositionZ))
            {
                flags |= physx::PxRigidDynamicLockFlag::eLOCK_LINEAR_Z;
            }
            if (HasConstraint(constraints, RigidbodyConstraints::FreezeRotationX))
            {
                flags |= physx::PxRigidDynamicLockFlag::eLOCK_ANGULAR_X;
            }
            if (HasConstraint(constraints, RigidbodyConstraints::FreezeRotationY))
            {
                flags |= physx::PxRigidDynamicLockFlag::eLOCK_ANGULAR_Y;
            }
            if (HasConstraint(constraints, RigidbodyConstraints::FreezeRotationZ))
            {
                flags |= physx::PxRigidDynamicLockFlag::eLOCK_ANGULAR_Z;
            }
            return flags;
        }

        /// <summary>
        /// PhysX の PxRigidDynamicLockFlags を Game側の Constraints に変換する
        /// </summary>
        /// <param name="flags">変換するPxRigidDynamicLockFlags</param>
        /// <returns>対応するConstraints</returns>
        RigidbodyConstraints Rigidbody::FromPxLockFlags(physx::PxRigidDynamicLockFlags flags)
        {
            RigidbodyConstraints constraints = RigidbodyConstraints::None;
            if (flags & physx::PxRigidDynamicLockFlag::eLOCK_LINEAR_X)
            {
                constraints |= RigidbodyConstraints::FreezePositionX;
            }
            if (flags & physx::PxRigidDynamicLockFlag::eLOCK_LINEAR_Y)
            {
                constraints |= RigidbodyConstraints::FreezePositionY;
            }
            if (flags & physx::PxRigidDynamicLockFlag::eLOCK_LINEAR_Z)
            {
                constraints |= RigidbodyConstraints::FreezePositionZ;
            }
            if (flags & physx::PxRigidDynamicLockFlag::eLOCK_ANGULAR_X)
            {
                constraints |= RigidbodyConstraints::FreezeRotationX;
            }
            if (flags & physx::PxRigidDynamicLockFlag::eLOCK_ANGULAR_Y)
            {
                constraints |= RigidbodyConstraints::FreezeRotationY;
            }
            if (flags & physx::PxRigidDynamicLockFlag::eLOCK_ANGULAR_Z)
            {
                constraints |= RigidbodyConstraints::FreezeRotationZ;
            }
            return constraints;
        }
    }  // namespace Component
}  // namespace Game