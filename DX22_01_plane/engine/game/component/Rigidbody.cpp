//インクルード=================================================
#include "Rigidbody.h"

#include <PxPhysicsAPI.h>
#include <algorithm>
#include <cmath>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Game/Object/GameObject.h"
#include "Engine/System/Physics/PhysXMathConversion.h"
#include "Transform.h"

//API
#include "Engine/API/PhysicsManagerAPI.h"

#ifdef _DEBUG
    #include <external/ImGui/imgui.h>
    #include <mutex>
    #include <unordered_set>

    #include "Engine/Game/Core/RenderLayer.h"
    #include "Engine/System/Debug/Primitive.h"
    #include "Engine/System/Scene/Renderer.h"
    #include "Engine/System/UI/Renderer.h"
#endif

namespace Game
{
    namespace Component
    {
        namespace
        {
#ifdef _DEBUG
            constexpr const char* RIGIDBODY_DEBUG_FUNCTION_NAME = "Rigidbody Debug";
            std::unordered_set<my::observer_ptr<Rigidbody>> g_rigidbodies;
            std::mutex g_rigidbodiesMutex;
            bool g_isCenterOfMassDebugDrawEnabled = false;
            float g_centerOfMassDebugRadius       = 0.25f;  // 全Rigidbody共通の表示半径 [m]
#endif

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
        /// <param name="owner">所属するゲームオブジェクト</param>
        Rigidbody::Rigidbody(Game::Object::GameObject& owner) :
            Component(owner),
            m_hasKinematicTarget(false),
            m_constraints(RigidbodyConstraints::None)
        {}

        /// <summary>
        /// アクターをデフォルト値で生成する。
        /// </summary>
        void Rigidbody::OnAwake()
        {
            if (!m_owner)
            {
                return;
            }
            m_pTransform = m_owner->GetTransform();

            // Transform の初期座標と回転を取得
            Common::Math::Vector3 pos    = m_pTransform->GetPosition();
            Common::Math::Quaternion rot = m_pTransform->GetRotationQuaternion();
            physx::PxTransform pxPose(System::Physics::ToPxVec3(pos), System::Physics::ToPxQuat(rot));

            // 動的アクター（剛体）を作成（この時点ではまだシーンには追加しない）
            auto physics = API::Physics().GetPhysics();
            m_pRigidDynamic.reset(physics ? physics->createRigidDynamic(pxPose) : nullptr);
            m_kinematicTargetPosition = pos;
            m_kinematicTargetRotation = rot;
            RefreshMassAndInertia();

#ifdef _DEBUG
            RegisterDebugDraw();
#endif
        }

        /// <summary>
        /// Rigidbodyの終了処理
        /// </summary>
        void Rigidbody::OnDestroy()
        {
            Deactivation();
#ifdef _DEBUG
            UnregisterDebugDraw();
#endif

            API::Physics().UnregisterResultReceiver(this);

            m_pRigidDynamic.reset();
            Component::OnDestroy();
        }

        /// <summary>
        /// Rigidbodyが有効化されたときの処理
        /// </summary>
        void Rigidbody::OnEnable()
        {
            if (!m_pRigidDynamic)
            {
                return;
            }

            // 非アクティブ中にTransformが変更されている可能性があるので、最新の姿勢をPhysXに適用
            Common::Math::Vector3 pos    = m_pTransform->GetPosition();
            Common::Math::Quaternion rot = m_pTransform->GetRotationQuaternion();
            physx::PxTransform currentPose(System::Physics::ToPxVec3(pos), System::Physics::ToPxQuat(rot));

            m_pRigidDynamic->setGlobalPose(currentPose);
            m_kinematicTargetPosition = pos;
            m_kinematicTargetRotation = rot;
            m_hasKinematicTarget      = false;

            // 物理シーンにアクターを追加してシミュレーションを開始
            if (!API::Physics().AddActor(*m_pRigidDynamic))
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

            if (m_pRigidDynamic)
            {
                (void)API::Physics().RemoveActor(*m_pRigidDynamic);
            }
        }

        /// <summary>
        /// 力を与える
        /// </summary>
        /// <param name="force">与える力量</param>
        /// <param name="mode">力の与え方の種類</param>
        void Rigidbody::AddForce(const Common::Math::Vector3& force, ForceMode mode)
        {
            if (!m_pRigidDynamic)
            {
                return;
            }

            m_pRigidDynamic->addForce(System::Physics::ToPxVec3(force), ToPxForceMode(mode));
        }

        /// <summary>
        /// 回転の力を与える
        /// </summary>
        /// <param name="torque">与える回転力</param>
        /// <param name="mode">力の与え方の種類</param>
        void Rigidbody::AddTorque(const Common::Math::Vector3& torque, ForceMode mode)
        {
            if (!m_pRigidDynamic)
            {
                return;
            }

            m_pRigidDynamic->addTorque(System::Physics::ToPxVec3(torque), ToPxForceMode(mode));
        }

        /// <summary>
        /// ワールド座標系の力を、アクターのローカル座標で指定した位置へ加える
        /// </summary>
        /// <param name="force">与える力量</param>
        /// <param name="localPosition">力を与えるローカル座標</param>
        void Rigidbody::AddForceAtLocalPosition(const Common::Math::Vector3& force, const Common::Math::Vector3& localPosition, ForceMode mode)
        {
            if (!m_pRigidDynamic)
            {
                return;
            }

            physx::PxRigidBodyExt::addForceAtLocalPos(*m_pRigidDynamic,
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
            if (m_pRigidDynamic)
            {
                SetMass(m_pRigidDynamic->getMass());
            }
        }

        /// <summary>
        /// Rigidbodyを指定位置へ移動させる
        /// </summary>
        /// <param name="position">移動先の位置</param>
        void Rigidbody::MovePosition(const Common::Math::Vector3& position)
        {
            if (!m_pRigidDynamic)
            {
                return;
            }

            physx::PxTransform pose = m_hasKinematicTarget ? System::Physics::ToPxTransform(m_kinematicTargetPosition, m_kinematicTargetRotation)
                                                           : m_pRigidDynamic->getGlobalPose();
            pose.p                  = System::Physics::ToPxVec3(position);

            if (IsKinematic() && m_pRigidDynamic->getScene())
            {
                m_pRigidDynamic->setKinematicTarget(pose);
                m_kinematicTargetPosition = System::Physics::ToVector3(pose.p);
                m_kinematicTargetRotation = System::Physics::ToQuaternion(pose.q);
                m_hasKinematicTarget      = true;
                return;
            }

            SetPose(System::Physics::ToVector3(pose.p), System::Physics::ToQuaternion(pose.q));
        }

        /// <summary>
        /// Rigidbodyを指定回転へ回転させる
        /// </summary>
        /// <param name="rotation">移動先の回転</param>
        void Rigidbody::MoveRotation(const Common::Math::Quaternion& rotation)
        {
            if (!m_pRigidDynamic)
            {
                return;
            }

            Common::Math::Quaternion normalizedRotation;
            rotation.Normalize(normalizedRotation);

            physx::PxTransform pose = m_hasKinematicTarget ? System::Physics::ToPxTransform(m_kinematicTargetPosition, m_kinematicTargetRotation)
                                                           : m_pRigidDynamic->getGlobalPose();
            pose.q                  = System::Physics::ToPxQuat(normalizedRotation);

            if (IsKinematic() && m_pRigidDynamic->getScene())
            {
                m_pRigidDynamic->setKinematicTarget(pose);
                m_kinematicTargetPosition = System::Physics::ToVector3(pose.p);
                m_kinematicTargetRotation = System::Physics::ToQuaternion(pose.q);
                m_hasKinematicTarget      = true;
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
            if (!m_pRigidDynamic)
            {
                return false;
            }

            if (shape.getGeometry().getType() == physx::PxGeometryType::eTRIANGLEMESH && !IsKinematic())
            {
                return false;
            }

            if (!m_pRigidDynamic->attachShape(shape))
            {
                return false;
            }

            RefreshMassAndInertia();

            return true;
        }

        /// <summary>
        /// 自身に接続されたShapeを取り外し、残った形状に合わせて慣性を更新する。
        /// </summary>
        /// <param name="shape">取り外す形状</param>
        void Rigidbody::DetachShape(physx::PxShape& shape)
        {
            if (!m_pRigidDynamic || shape.getActor() != m_pRigidDynamic.get())
            {
                return;
            }

            m_pRigidDynamic->detachShape(shape);
            if (m_pRigidDynamic->getNbShapes() > 0)
            {
                RefreshMassAndInertia();
            }
        }

        /// <summary>
        /// キネマティックかどうかを判定する
        /// </summary>
        /// <returns>キネマティックかどうか</returns>
        bool Rigidbody::IsKinematic() const
        {
            return m_pRigidDynamic ? static_cast<bool>(m_pRigidDynamic->getRigidBodyFlags() & physx::PxRigidBodyFlag::eKINEMATIC) : false;
        }

        /// <summary>
        /// 現在の速度を取得する
        /// </summary>
        /// <returns>現在の速度</returns>
        Common::Math::Vector3 Rigidbody::GetVelocity() const
        {
            return m_pRigidDynamic ? System::Physics::ToVector3(m_pRigidDynamic->getLinearVelocity()) : Common::Math::Vector3::Zero;
        }

        /// <summary>
        /// 現在の角速度を取得する
        /// </summary>
        /// <returns>現在の角速度</returns>
        Common::Math::Vector3 Rigidbody::GetAngularVelocity() const
        {
            return m_pRigidDynamic ? System::Physics::ToVector3(m_pRigidDynamic->getAngularVelocity()) : Common::Math::Vector3::Zero;
        }

        /// <summary>
        /// 水平方向の速度を取得する
        /// </summary>
        /// <returns>水平方向の速度</returns>
        Common::Math::Vector3 Rigidbody::GetHorizontalVelocity() const
        {
            Common::Math::Vector3 v = GetVelocity();
            return Common::Math::Vector3(v.x, 0.0f, v.z);  // Y成分（上下）だけを 0.0f にして返す
        }

        /// <summary>
        /// 指定した位置での速度を取得する
        /// </summary>
        /// <param name="worldPosition">ワールド座標系での位置</param>
        /// <returns>指定した位置での速度</returns>
        Common::Math::Vector3 Rigidbody::GetVelocityAtPosition(const Common::Math::Vector3& worldPosition) const
        {
            return m_pRigidDynamic ? System::Physics::ToVector3(
                                         physx::PxRigidBodyExt::getVelocityAtPos(*m_pRigidDynamic, System::Physics::ToPxVec3(worldPosition)))
                                   : Common::Math::Vector3::Zero;
        }

        /// <summary>
        /// 現在の質量を取得する
        /// </summary>
        /// <returns>現在の質量</returns>
        float Rigidbody::GetMass() const
        {
            return m_pRigidDynamic ? m_pRigidDynamic->getMass() : 0.0f;
        }

        /// <summary>
        /// 現在の重心オフセットを取得する
        /// </summary>
        /// <returns>現在の重心オフセット</returns>
        Common::Math::Vector3 Rigidbody::GetCenterOfMassOffset() const
        {
            return m_centerOfMassOffset;
        }

        /// <summary>
        /// 現在のドラッグ（空気抵抗）を取得する
        /// </summary>
        /// <returns>現在のドラッグ</returns>
        float Rigidbody::GetDrag() const
        {
            return m_pRigidDynamic ? m_pRigidDynamic->getLinearDamping() : 0.0f;
        }

        /// <summary>
        /// 現在のPhysicsActorHandleを取得する
        /// </summary>
        /// <returns>現在のPhysicsActorHandle</returns>
        System::Physics::PhysicsActorHandle Rigidbody::GetActorHandle() const
        {
            return System::Physics::PhysicsActorHandle(m_pRigidDynamic.get());
        }

        /// <summary>
        /// 現在のRigidbodyの制約を取得する
        /// </summary>
        /// <returns>現在のRigidbodyの制約</returns>
        RigidbodyConstraints Rigidbody::GetConstraints() const
        {
            return m_constraints;
        }

        /// <summary>
        /// Rigidbodyの位置と回転を設定する
        /// </summary>
        /// <param name="position">設定する位置</param>
        /// <param name="rotation">設定する回転</param>
        void Rigidbody::SetPose(const Common::Math::Vector3& position, const Common::Math::Quaternion& rotation)
        {
            ApplyPose(position, rotation);
        }

        /// <summary>
        /// Rigidbodyの速度を設定する
        /// </summary>
        /// <param name="velocity">設定する速度</param>
        void Rigidbody::SetVelocity(const Common::Math::Vector3& velocity)
        {
            if (m_pRigidDynamic)
            {
                m_pRigidDynamic->setLinearVelocity(System::Physics::ToPxVec3(velocity));
            }
        }

        /// <summary>
        /// Rigidbodyの角速度を設定する
        /// </summary>
        /// <param name="angularVelocity">設定する角速度</param>
        void Rigidbody::SetAngularVelocity(const Common::Math::Vector3& angularVelocity)
        {
            if (m_pRigidDynamic)
            {
                m_pRigidDynamic->setAngularVelocity(System::Physics::ToPxVec3(angularVelocity));
            }
        }

        /// <summary>
        /// Rigidbodyの最大角速度を設定する
        /// </summary>
        /// <param name="speed">設定する最大角速度</param>
        void Rigidbody::SetMaxAngularVelocity(float speed)
        {
            if (m_pRigidDynamic)
            {
                m_pRigidDynamic->setMaxAngularVelocity((std::max)(speed, 0.0f));
            }
        }

        /// <summary>
        /// 接触時のめり込みを解消するために加える速度の上限を設定する
        /// </summary>
        /// <param name="speed">めり込み解消速度の上限 [m/s]（正の値）</param>
        void Rigidbody::SetMaxDepenetrationVelocity(float speed)
        {
            if (m_pRigidDynamic && speed > 0.0f && speed <= PX_MAX_F32)
            {
                m_pRigidDynamic->setMaxDepenetrationVelocity(speed);
            }
        }

        /// <summary>
        /// Rigidbodyの重力の使用を設定する
        /// </summary>
        /// <param name="use">重力を使用するかどうか</param>
        void Rigidbody::SetUseGravity(bool use)
        {
            if (m_pRigidDynamic)
            {
                m_pRigidDynamic->setActorFlag(physx::PxActorFlag::eDISABLE_GRAVITY, !use);
            }
        }

        /// <summary>
        /// Rigidbodyの質量を設定する
        /// </summary>
        /// <param name="mass">設定する質量</param>
        void Rigidbody::SetMass(float mass)
        {
            if (m_pRigidDynamic)
            {
                // 地形の三角形メッシュから体積・慣性を計算しない。
                for (physx::PxU32 i = 0; i < m_pRigidDynamic->getNbShapes(); ++i)
                {
                    physx::PxShape* shape = nullptr;
                    m_pRigidDynamic->getShapes(&shape, 1, i);
                    if (shape && shape->getGeometry().getType() == physx::PxGeometryType::eTRIANGLEMESH)
                    {
                        m_pRigidDynamic->setMass(std::max(mass, 0.0001f));
                        return;
                    }
                }
                // 質量を設定すると同時に、現在アタッチされている形状から慣性テンソルを再計算する
                if (physx::PxRigidBodyExt::setMassAndUpdateInertia(*m_pRigidDynamic, std::max(mass, 0.0001f)))
                {
                    // 毎回形状から求め直した重心に加えるため、繰り返してもずれが累積しない。
                    // 操作感の調整として重心だけを移し、形状由来の慣性テンソル・主軸は維持する。
                    auto massPose = m_pRigidDynamic->getCMassLocalPose();
                    massPose.p += System::Physics::ToPxVec3(m_centerOfMassOffset);
                    m_pRigidDynamic->setCMassLocalPose(massPose);
                }
            }
        }

        /// <summary>
        /// 形状から計算した重心に対する調整量を設定する。当たり判定や見た目は移動しない。
        /// </summary>
        /// <param name="offset">アクターのローカル座標系での調整量 [m]（Transformのスケールは掛けない）</param>
        void Rigidbody::SetCenterOfMassOffset(const Common::Math::Vector3& offset)
        {
            if (!std::isfinite(offset.x) || !std::isfinite(offset.y) || !std::isfinite(offset.z))
            {
                return;
            }

            m_centerOfMassOffset = offset;
            RefreshMassAndInertia();
        }

        /// <summary>
        /// Rigidbodyの線形ドラッグを設定する
        /// </summary>
        /// <param name="drag">設定する線形ドラッグ</param>
        void Rigidbody::SetDrag(float drag)
        {
            if (m_pRigidDynamic)
            {
                m_pRigidDynamic->setLinearDamping(std::max(drag, 0.0f));
            }
        }

        /// <summary>
        /// Rigidbodyの角速度ドラッグを設定する
        /// </summary>
        /// <param name="drag">設定する角速度ドラッグ</param>
        void Rigidbody::SetAngularDrag(float drag)
        {
            if (m_pRigidDynamic)
            {
                m_pRigidDynamic->setAngularDamping((std::max)(drag, 0.0f));
            }
        }

        /// <summary>
        /// Rigidbodyのソルバー反復回数を設定する
        /// </summary>
        /// <param name="position">位置の反復回数</param>
        /// <param name="velocity">速度の反復回数</param>
        void Rigidbody::SetSolverIterations(unsigned int position, unsigned int velocity)
        {
            if (m_pRigidDynamic)
            {
                m_pRigidDynamic->setSolverIterationCounts(std::clamp(position, 1u, 255u), std::clamp(velocity, 1u, 255u));
            }
        }

        /// <summary>
        /// Rigidbodyの予測接触を使用するかどうかを設定する
        /// </summary>
        /// <param name="enabled">予測接触を使用するかどうか</param>
        void Rigidbody::SetUseSpeculativeCCD(bool enabled)
        {
            // 予測接触をジョイントと同じソルバーで解き、接続された軽い剛体の高速落下を扱う。
            if (m_pRigidDynamic)
            {
                m_pRigidDynamic->setRigidBodyFlag(physx::PxRigidBodyFlag::eENABLE_SPECULATIVE_CCD, enabled);
            }
        }

        /// <summary>
        /// Rigidbodyをキネマティックに設定するかどうかを設定する
        /// </summary>
        /// <param name="isKinematic">キネマティックにするかどうか</param>
        void Rigidbody::SetKinematic(bool isKinematic)
        {
            if (m_pRigidDynamic)
            {
                if (!isKinematic)
                {
                    // 無効化中の地形も、再有効化したときに不正にならないよう保護する。
                    for (physx::PxU32 i = 0; i < m_pRigidDynamic->getNbShapes(); ++i)
                    {
                        physx::PxShape* shape = nullptr;
                        m_pRigidDynamic->getShapes(&shape, 1, i);
                        if (shape && shape->getGeometry().getType() == physx::PxGeometryType::eTRIANGLEMESH)
                        {
                            return;
                        }
                    }
                }
                m_pRigidDynamic->setRigidBodyFlag(physx::PxRigidBodyFlag::eKINEMATIC, isKinematic);
                if (!isKinematic)
                {
                    m_hasKinematicTarget = false;
                }
            }
        }

        /// <summary>
        /// Rigidbodyの制約を設定する
        /// </summary>
        /// <param name="constraints">設定する制約</param>
        void Rigidbody::SetConstraints(RigidbodyConstraints constraints)
        {
            if (m_constraints != constraints)
            {
                m_constraints = constraints;
                ApplyConstraints();
            }
        }

        /// <summary>
        /// Rigidbodyの位置と回転を即時に変更する内部関数
        /// </summary>
        /// <param name="position">変更後の位置</param>
        /// <param name="rotation">変更後の回転</param>
        /// <returns>変更に成功したかどうか</returns>
        void Rigidbody::ApplyPose(const Common::Math::Vector3& position, const Common::Math::Quaternion& rotation)
        {
            if (!m_pRigidDynamic)
            {
                return;
            }

            Common::Math::Quaternion normalizedRotation;
            rotation.Normalize(normalizedRotation);

            const physx::PxTransform pose(System::Physics::ToPxVec3(position), System::Physics::ToPxQuat(normalizedRotation));

            m_pRigidDynamic->setGlobalPose(pose);

            m_kinematicTargetPosition = System::Physics::ToVector3(pose.p);
            m_kinematicTargetRotation = System::Physics::ToQuaternion(pose.q);
            m_hasKinematicTarget      = false;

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
            if (!m_pRigidDynamic)
            {
                return;
            }

            m_pRigidDynamic->setRigidDynamicLockFlags(ToPxLockFlags(m_constraints));
        }

        /// <summary>
        /// <para>PhysX側の計算結果をTransformへ反映する内部関数</para>
        /// <para>PhysicsManagerでインターフェースを通じて呼び出される</para>
        /// </summary>
        void Rigidbody::ApplyPhysicsResult()
        {
            // 毎フレームの物理計算（重力、衝突解決、速度減衰）はすべてPhysXが行うため、
            // ここでは「計算結果を Transform に書き戻す（同期する）」だけを行います。

            if (m_pRigidDynamic && m_pTransform)
            {
                physx::PxTransform pxPose = m_pRigidDynamic->getGlobalPose();

                // 位置の同期
                m_pTransform->SetPosition(System::Physics::ToVector3(pxPose.p));
                // 回転の同期
                m_pTransform->SetRotation(System::Physics::ToQuaternion(pxPose.q));
            }

            m_hasKinematicTarget = false;
        }

#ifdef _DEBUG
        /// <summary>
        /// 最初のRigidbodyで操作パネルとデバッグ描画を登録する。
        /// </summary>
        void Rigidbody::RegisterDebugDraw()
        {
            std::lock_guard<std::mutex> lock(g_rigidbodiesMutex);

            if (g_rigidbodies.emplace(this).second && g_rigidbodies.size() == 1)
            {
                System::UI::RegisterPanel(RIGIDBODY_DEBUG_FUNCTION_NAME, DebugDrawMenu);
                System::Scene::RegisterDebugDraw(RIGIDBODY_DEBUG_FUNCTION_NAME, Core::ToRenderLayer(Core::Layer::WORLD_OBJECT).id, DebugDrawAll);
            }
        }

        /// <summary>
        /// 最後のRigidbodyで操作パネルとデバッグ描画の登録を解除する。
        /// </summary>
        void Rigidbody::UnregisterDebugDraw()
        {
            std::lock_guard<std::mutex> lock(g_rigidbodiesMutex);

            if (g_rigidbodies.erase(this) > 0 && g_rigidbodies.empty())
            {
                System::Scene::UnregisterDebugDraw(RIGIDBODY_DEBUG_FUNCTION_NAME);
                System::UI::UnregisterPanel(RIGIDBODY_DEBUG_FUNCTION_NAME);
            }
        }

        /// <summary>
        /// 重心の表示切り替えとスフィア半径の調整UIを表示する。
        /// </summary>
        void Rigidbody::DebugDrawMenu()
        {
            std::lock_guard<std::mutex> lock(g_rigidbodiesMutex);

            if (ImGui::Begin("Rigidbody Debug"))
            {
                ImGui::Checkbox("Draw Centers of Mass", &g_isCenterOfMassDebugDrawEnabled);
                ImGui::DragFloat("Sphere Radius (m)", &g_centerOfMassDebugRadius, 0.01f, 0.01f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
                ImGui::Text("Rigidbody Count: %zu", g_rigidbodies.size());
            }
            ImGui::End();

            g_centerOfMassDebugRadius = std::isfinite(g_centerOfMassDebugRadius) ? std::clamp(g_centerOfMassDebugRadius, 0.01f, 10.0f) : 0.25f;
        }

        /// <summary>
        /// 描画中のシーンに所属するRigidbodyの重心を表示する。
        /// </summary>
        /// <param name="scene">描画中のシーン</param>
        void Rigidbody::DebugDrawAll(const System::Scene::Scene& scene)
        {
            std::lock_guard<std::mutex> lock(g_rigidbodiesMutex);

            if (!g_isCenterOfMassDebugDrawEnabled)
            {
                return;
            }

            for (const auto body : g_rigidbodies)
            {
                if (body && body->GetScene().get() == &scene)
                {
                    body->DebugDraw(g_centerOfMassDebugRadius);
                }
            }
        }

        /// <summary>
        /// PhysXが保持する実際の重心をワールド座標へ変換し、ワイヤースフィアで表示する。
        /// </summary>
        /// <param name="radius">ワイヤースフィアの半径</param>
        void Rigidbody::DebugDraw(float radius) const
        {
            if (!m_pRigidDynamic)
            {
                return;
            }

            const auto massPose = m_pRigidDynamic->getGlobalPose() * m_pRigidDynamic->getCMassLocalPose();
            const auto position = System::Physics::ToVector3(massPose.p);
            // 表示半径はワールド単位とし、モデルのスケールは掛けない。
            const auto world = Common::Math::Matrix::CreateScale(radius) * Common::Math::Matrix::CreateTranslation(position);
            const Common::Math::Color color =
                IsActiveInHierarchy() ? Common::Math::Color(1.0f, 0.4f, 0.0f, 1.0f) : Common::Math::Color(0.5f, 0.5f, 0.5f, 1.0f);
            System::Debug::Primitive::SetColor(color);
            System::Debug::Primitive::SetWorldMatrix(world.Transpose());
            // 車体の中にある重心も見えるよう、Colliderのデバッグ表示と同様に深度テストを無効にする。
            System::Debug::Primitive::DrawWireSphere(false);
        }
#endif
    }  // namespace Component
}  // namespace Game
