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
        namespace
        {
            /// <summary>
            /// Game側の ForceMode を PhysX の PxForceMode に変換する内部関数
            /// </summary>
            /// <param name="mode">変換するForceMode</param>
            /// <returns>対応するPxForceMode</returns>
            physx::PxForceMode::Enum ToPxForceMode(ForceMode mode)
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
            physx::PxRigidDynamicLockFlags ToPxLockFlags(RigidbodyConstraints constraints)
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
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        Rigidbody::Rigidbody() :
            m_pxRigidDynamic(nullptr),
            m_hasKinematicTarget(false),
            m_constraints(RigidbodyConstraints::None)
        {}

        /// <summary>
        /// アクターをデフォルト値で生成する。
        /// </summary>
        void Rigidbody::Initialize()
        {
            if (!m_owner)
            {
                return;
            }
            m_pTransform = m_owner->GetTransform();

            // Transform の初期座標と回転を取得
            DSMath::Vector3 pos    = m_pTransform->GetPosition();
            DSMath::Quaternion rot = m_pTransform->GetRotationQuaternion();
            physx::PxTransform pxPose(System::Physics::ToPxVec3(pos), System::Physics::ToPxQuat(rot));

            // 動的アクター（剛体）を作成（この時点ではまだシーンには追加しない）
            m_pxRigidDynamic  = API::Physics().CreateRigidDynamic(pxPose);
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

            // 非アクティブ中にTransformが変更されている可能性があるので、最新の姿勢をPhysXに適用
            DSMath::Vector3 pos    = m_pTransform->GetPosition();
            DSMath::Quaternion rot = m_pTransform->GetRotationQuaternion();
            physx::PxTransform currentPose(System::Physics::ToPxVec3(pos), System::Physics::ToPxQuat(rot));

            m_pxRigidDynamic->setGlobalPose(currentPose);
            m_kinematicTarget    = currentPose;
            m_hasKinematicTarget = false;

            // 物理シーンにアクターを追加してシミュレーションを開始
            if (!API::Physics().AddActor(*m_pxRigidDynamic))
            {
                return;
            }

            API::Physics().RegisterResultReceiver(this);
        }

        /// <summary>
        /// Rigidbodyが無効化されたときの処理
        /// </summary>
        void Rigidbody::OnDisable()
        {
            API::Physics().UnregisterResultReceiver(this);

            if (m_pxRigidDynamic)
            {
                (void)API::Physics().RemoveActor(*m_pxRigidDynamic);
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

            m_pxRigidDynamic->addForce(System::Physics::ToPxVec3(force), ToPxForceMode(mode));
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

            m_pxRigidDynamic->addTorque(System::Physics::ToPxVec3(torque), ToPxForceMode(mode));
        }

        /// <summary>
        /// ワールド座標系の力を、アクターのローカル座標で指定した位置へ加える
        /// </summary>
        /// <param name="force">与える力量</param>
        /// <param name="localPosition">力を与えるローカル座標</param>
        void Rigidbody::AddForceAtLocalPosition(const DSMath::Vector3& force,
                                                const DSMath::Vector3& localPosition,
                                                ForceMode mode)
        {
            if (!m_pxRigidDynamic)
            {
                return;
            }

            physx::PxRigidBodyExt::addForceAtLocalPos(*m_pxRigidDynamic,
                                                      System::Physics::ToPxVec3(force),
                                                      System::Physics::ToPxVec3(localPosition),
                                                      ToPxForceMode(mode));
        }

        /// <summary>
        /// 指定したフラグを追加する
        /// </summary>
        /// <param name="constraints">追加する制約のフラグ</param>
        void Rigidbody::AddConstraints(RigidbodyConstraints constraints)
        {
            SetConstraints(m_constraints | constraints);
        }

        /// <summary>
        /// 指定したフラグを解除する
        /// </summary>
        /// <param name="constraints">解除する制約のフラグ</param>
        void Rigidbody::RemoveConstraints(RigidbodyConstraints constraints)
        {
            SetConstraints(m_constraints & ~constraints);
        }

        /// <summary>
        /// すべての制約を解除する
        /// </summary>
        void Rigidbody::ClearConstraints()
        {
            SetConstraints(RigidbodyConstraints::None);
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
            pose.p                  = System::Physics::ToPxVec3(position);

            if (IsKinematic() && m_pxRigidDynamic->getScene())
            {
                m_pxRigidDynamic->setKinematicTarget(pose);
                m_kinematicTarget    = pose;
                m_hasKinematicTarget = true;
                return;
            }

            SetPose(System::Physics::ToVector3(pose.p), System::Physics::ToQuaternion(pose.q));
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

            DSMath::Quaternion normalizedRotation;
            rotation.Normalize(normalizedRotation);

            physx::PxTransform pose = m_hasKinematicTarget ? m_kinematicTarget : m_pxRigidDynamic->getGlobalPose();
            pose.q                  = System::Physics::ToPxQuat(normalizedRotation);

            if (IsKinematic() && m_pxRigidDynamic->getScene())
            {
                m_pxRigidDynamic->setKinematicTarget(pose);
                m_kinematicTarget    = pose;
                m_hasKinematicTarget = true;
                return;
            }

            SetPose(System::Physics::ToVector3(pose.p), System::Physics::ToQuaternion(pose.q));
        }

        /// <summary>
        /// 指定したShapeをRigidbodyにアタッチする
        /// </summary>
        /// <param name="shape">アタッチするShape</param>
        /// <returns>アタッチに成功したかどうか</returns>
        bool Rigidbody::AttachShape(physx::PxShape& shape)
        {
            if (!m_pxRigidDynamic)
            {
                return false;
            }

            m_pxRigidDynamic->attachShape(shape);
            RefreshMassAndInertia();

            return true;
        }

        /// <summary>
        /// Rigidbodyの位置と回転を即時に変更する内部関数
        /// </summary>
        /// <param name="position">変更後の位置</param>
        /// <param name="rotation">変更後の回転</param>
        /// <returns>変更に成功したかどうか</returns>
        void Rigidbody::ApplyPose(const DSMath::Vector3& position, const DSMath::Quaternion& rotation)
        {
            if (!m_pxRigidDynamic)
            {
                return;
            }

            DSMath::Quaternion normalizedRotation;
            rotation.Normalize(normalizedRotation);

            const physx::PxTransform pose(System::Physics::ToPxVec3(position),
                                          System::Physics::ToPxQuat(normalizedRotation));

            m_pxRigidDynamic->setGlobalPose(pose);

            m_kinematicTarget    = pose;
            m_hasKinematicTarget = false;

            // トランスフォームも同期させる
            if (m_pTransform)
            {
                m_pTransform->SetPosition(position);
                m_pTransform->SetRotation(rotation);
            }
        }

        /// <summary>
        /// 現在のConstraintsをPhysX側に適用する内部関数
        /// </summary>
        void Rigidbody::ApplyConstraints()
        {
            if (!m_pxRigidDynamic)
            {
                return;
            }

            m_pxRigidDynamic->setRigidDynamicLockFlags(ToPxLockFlags(m_constraints));
        }

        /// <summary>
        /// <para>PhysX側の計算結果をTransformへ反映する内部関数</para>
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
                m_pTransform->SetPosition(System::Physics::ToVector3(pxPose.p));
                // 回転の同期
                m_pTransform->SetRotation(System::Physics::ToQuaternion(pxPose.q));
            }

            m_hasKinematicTarget = false;
        }
    }  // namespace Component
}  // namespace Game
