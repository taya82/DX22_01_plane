//インクルード=================================================
#include "Rigidbody.h"

#include "Transform.h"
#include "engine/game/object/GameObject.h"

//API
#include "engine/api/PhysicsManagerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// アクターをデフォルト値で生成する。
        /// </summary>
        void Rigidbody::Initialize()
        {
            if (!m_owner)
            {
                return;
            }
            m_pTransform = m_owner->transform();

            // PhysicsManager から PhysX のコア機能を取得（Sceneはこの段階では不要）
            auto physics = API::Physics().physics();
            if (!physics)
            {
                return;
            }

            // Transform の初期座標と回転を取得
            DSMath::Vector3 pos    = m_pTransform->position();
            DSMath::Quaternion rot = m_pTransform->rotationQuaternion();
            physx::PxTransform pxPose(physx::PxVec3(pos.x, pos.y, pos.z), physx::PxQuat(rot.x, rot.y, rot.z, rot.w));

            // 動的アクター（剛体）を作成（この時点ではまだシーンには追加しない）
            m_pxRigidDynamic = physics->createRigidDynamic(pxPose);
            m_kinematicTarget = pxPose;
        }

        /// <summary>
        /// Rigidbodyの終了処理
        /// </summary>
        void Rigidbody::Finalize()
        {
            API::Physics().UnregisterResultReceiver(this);

            if (!m_pxRigidDynamic)
            {
                return;
            }

            // メモリの解放（PhysXオブジェクトの完全破棄）
            m_pxRigidDynamic->release();
            m_pxRigidDynamic = nullptr;
        }

        /// <summary>
        /// Rigidbodyが有効化されたときの処理
        /// </summary>
        void Rigidbody::OnEnable()
        {
            if (!m_pxRigidDynamic)
            {
                return;
            }

            auto scene = API::Physics().scene();
            if (!scene)
            {
                return;
            }

            // 非アクティブ中にTransformが変更されている可能性があるので、最新の姿勢をPhysXに適用
            DSMath::Vector3 pos    = m_pTransform->position();
            DSMath::Quaternion rot = m_pTransform->rotationQuaternion();
            physx::PxTransform currentPose(physx::PxVec3(pos.x, pos.y, pos.z),
                                           physx::PxQuat(rot.x, rot.y, rot.z, rot.w));

            m_pxRigidDynamic->setGlobalPose(currentPose);
            m_kinematicTarget    = currentPose;
            m_hasKinematicTarget = false;

            // 物理シーンにアクターを追加してシミュレーションを開始
            scene->addActor(*m_pxRigidDynamic);

            API::Physics().RegisterResultReceiver(this);
        }

        /// <summary>
        /// Rigidbodyが無効化されたときの処理
        /// </summary>
        void Rigidbody::OnDisable()
        {
            API::Physics().UnregisterResultReceiver(this);

            if (!m_pxRigidDynamic)
            {
                return;
            }

            // アクターが現在物理シーンに存在するか確認（二重削除防止）
            if (m_pxRigidDynamic->getScene())
            {
                if (auto scene = API::Physics().scene())
                {
                    // 物理シミュレーションから離脱（メモリは解放しない）
                    scene->removeActor(*m_pxRigidDynamic);
                }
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

            m_pxRigidDynamic->addForce(physx::PxVec3(force.x, force.y, force.z), ToPxForceMode(mode));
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

            m_pxRigidDynamic->addTorque(physx::PxVec3(torque.x, torque.y, torque.z), ToPxForceMode(mode));
        }

        /// <summary>
        /// ワールド座標系の力を、アクターのローカル座標で指定した位置へ加える
        /// </summary>
        void Rigidbody::AddForceAtLocalPosition(
            const DSMath::Vector3& force,
            const DSMath::Vector3& localPosition)
        {
            if (!m_pxRigidDynamic)
            {
                return;
            }

            physx::PxRigidBodyExt::addForceAtLocalPos(
                *m_pxRigidDynamic,
                physx::PxVec3(force.x, force.y, force.z),
                physx::PxVec3(localPosition.x, localPosition.y, localPosition.z),
                physx::PxForceMode::eFORCE);
        }

        /// <summary>
        /// ワールド座標上の指定位置における剛体の速度を取得する
        /// </summary>
        DSMath::Vector3 Rigidbody::VelocityAtPosition(const DSMath::Vector3& worldPosition) const
        {
            if (!m_pxRigidDynamic)
            {
                return DSMath::Vector3::Zero;
            }

            const physx::PxVec3 velocity = physx::PxRigidBodyExt::getVelocityAtPos(
                *m_pxRigidDynamic,
                physx::PxVec3(worldPosition.x, worldPosition.y, worldPosition.z));

            return DSMath::Vector3(velocity.x, velocity.y, velocity.z);
        }

        /// <summary>
        /// 指定したフラグを追加する
        /// </summary>
        /// <param name="flag">追加する制約のフラグ</param>
        void Rigidbody::AddConstraint(RigidbodyConstraints flag)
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
        void Rigidbody::RemoveConstraint(RigidbodyConstraints flag)
        {
            if (m_pxRigidDynamic)
            {
                m_pxRigidDynamic->setRigidDynamicLockFlags(m_pxRigidDynamic->getRigidDynamicLockFlags()
                                                           & ~ToPxLockFlags(flag));
            }
        }

        /// <summary>
        /// 現在の質量を維持したまま、アタッチされている全Shapeの形状から慣性テンソルを再計算する
        /// </summary>
        void Rigidbody::RefreshMassAndInertia()
        {
            if (m_pxRigidDynamic)
            {
                physx::PxRigidBodyExt::setMassAndUpdateInertia(*m_pxRigidDynamic, m_pxRigidDynamic->getMass());
            }
        }

        /// <summary>
        /// Rigidbodyを指定位置へ移動させる
        /// </summary>
        /// <param name="position">移動先の位置</param>
        void Rigidbody::MovePosition(const DSMath::Vector3& position)
        {
            if (!m_pxRigidDynamic)
            {
                return;
            }

            physx::PxTransform pose = m_hasKinematicTarget ? m_kinematicTarget : m_pxRigidDynamic->getGlobalPose();
            pose.p                  = physx::PxVec3(position.x, position.y, position.z);

            if (IsKinematic() && m_pxRigidDynamic->getScene())
            {
                m_pxRigidDynamic->setKinematicTarget(pose);
                m_kinematicTarget    = pose;
                m_hasKinematicTarget = true;
                return;
            }

            SetPosition(position);
        }

        /// <summary>
        /// Rigidbodyを指定回転へ回転させる
        /// </summary>
        /// <param name="rotation">移動先の回転</param>
        void Rigidbody::MoveRotation(const DSMath::Quaternion& rotation)
        {
            if (!m_pxRigidDynamic)
            {
                return;
            }

            physx::PxTransform pose = m_hasKinematicTarget ? m_kinematicTarget : m_pxRigidDynamic->getGlobalPose();
            pose.q                  = physx::PxQuat(rotation.x, rotation.y, rotation.z, rotation.w);

            if (IsKinematic() && m_pxRigidDynamic->getScene())
            {
                m_pxRigidDynamic->setKinematicTarget(pose);
                m_kinematicTarget    = pose;
                m_hasKinematicTarget = true;
                return;
            }

            SetRotation(rotation);
        }

        /// <summary>
        /// Rigidbodyの位置を即時に変更する
        /// </summary>
        /// <param name="position">変更後の位置</param>
        void Rigidbody::SetPosition(const DSMath::Vector3& position)
        {
            if (!m_pxRigidDynamic)
            {
                return;
            }

            physx::PxTransform pose = m_pxRigidDynamic->getGlobalPose();
            pose.p                  = physx::PxVec3(position.x, position.y, position.z);
            m_pxRigidDynamic->setGlobalPose(pose);
            m_kinematicTarget    = pose;
            m_hasKinematicTarget = false;

            if (m_pTransform)
            {
                m_pTransform->SetPosition(position);
            }
        }

        /// <summary>
        /// Rigidbodyの回転を即時に変更する
        /// </summary>
        /// <param name="rotation">変更後の回転</param>
        void Rigidbody::SetRotation(const DSMath::Quaternion& rotation)
        {
            if (!m_pxRigidDynamic)
            {
                return;
            }

            physx::PxTransform pose = m_pxRigidDynamic->getGlobalPose();
            pose.q                  = physx::PxQuat(rotation.x, rotation.y, rotation.z, rotation.w);
            m_pxRigidDynamic->setGlobalPose(pose);
            m_kinematicTarget    = pose;
            m_hasKinematicTarget = false;

            if (m_pTransform)
            {
                m_pTransform->SetRotation(rotation);
            }
        }

        /// <summary>
        /// <para>PhysX側の計算結果をTransformへ反映する</para>
        /// <para>PhysicsManagerでインターフェースを通じて呼び出される</para>
        /// </summary>
        void Rigidbody::ApplyPhysicsResult()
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

            m_hasKinematicTarget = false;
        }

        /// <summary>
        /// Game側の ForceMode を PhysX の PxForceMode に変換する内部関数
        /// </summary>
        /// <param name="mode">変換するForceMode</param>
        /// <returns>対応するPxForceMode</returns>
        physx::PxForceMode::Enum Rigidbody::ToPxForceMode(ForceMode mode)
        {
            switch (mode)
            {
                case ForceMode::FORCE:
                    return physx::PxForceMode::eFORCE;

                case ForceMode::IMPULSE:
                    return physx::PxForceMode::eIMPULSE;

                case ForceMode::VELOCITY_CHANGE:
                    return physx::PxForceMode::eVELOCITY_CHANGE;

                case ForceMode::ACCELERATION:
                    return physx::PxForceMode::eACCELERATION;
            }

            return physx::PxForceMode::eFORCE;
        }

        /// <summary>
        /// Game側の Constraints を PhysX の PxRigidDynamicLockFlags に変換する内部関数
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
        /// PhysX の PxRigidDynamicLockFlags を Game側の Constraints に変換する内部関数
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
