//インクルード=================================================
#include "WheelCollider.h"

#include <geometry/PxConvexCoreGeometry.h>

#include "Rigidbody.h"
#include "engine/api/PhysicsManagerAPI.h"
#include "engine/system/physics/PhysXMathConversion.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="scene">所属するシーン</param>
        WheelCollider::WheelCollider(my::observer_ptr<Scene::GameScene> scene) :
            Collider(scene, Type::Wheel, true),
            m_radius(0.5f),
            m_width(0.3f)
        {}

        /// <summary>
        /// 車体の剛体に、質量・衝突反応を持たない検索専用の円柱を追加する。
        /// </summary>
        void WheelCollider::Initialize()
        {
            if (m_pShape)
            {
                return;
            }

            Collider::Initialize();

            auto physics = API::Physics().GetPhysics();
            if (!physics || !m_pRigidbody || !m_pMaterial)
            {
                return;
            }

            const physx::PxConvexCoreGeometry geometry(physx::PxConvexCore::Cylinder(m_width, m_radius));
            m_pShape.reset(physics->createShape(geometry, *m_pMaterial, true, physx::PxShapeFlag::eSCENE_QUERY_SHAPE));
            if (m_pShape && !AttachShape())
            {
                m_pShape.reset();
            }
        }

        /// <summary>
        /// 操舵角をコライダーのローカル姿勢へ反映する。
        /// </summary>
        void WheelCollider::ApplySteeringAngle(float radians)
        {
            if (!m_pShape || !std::isfinite(radians))
            {
                return;
            }
            auto pose = m_pShape->getLocalPose();
            pose.q    = physx::PxQuat(radians, physx::PxVec3(0, 1, 0));
            m_pShape->setLocalPose(pose);
        }

        /// <summary>
        /// 自車体を除外して円柱を下へSweepする。壁に近い法線は支持面として採用しない。
        /// </summary>
        /// <param name="localAnchor">サスペンションの取り付け位置（ローカル座標）</param>
        /// <param name="restLength">サスペンションの自然長（最大ストロークを収容する）</param>
        /// <returns>接地情報</returns>
        std::optional<System::Physics::SweepHit> WheelCollider::SweepGround(const DSMath::Vector3& localAnchor,
                                                                            float restLength) const
        {
            if (!IsActiveInHierarchy() || !m_pShape || !m_pRigidbody)
            {
                return std::nullopt;
            }
            const auto actor = m_pRigidbody->GetActorHandle().GetActor();
            if (!actor)
            {
                return std::nullopt;
            }
            const auto bodyPose = actor->getGlobalPose();
            auto localPose      = m_pShape->getLocalPose();
            // 円柱が路面と重なった位置からのSweepは結果が得られない場合があるため、検索開始点だけを上げる。
            // 取得距離からこの分を引き、実際のコライダー移動はサスペンションのストローク内に収める。
            const float queryLift = m_radius + 0.01f;
            localPose.p           = System::Physics::ToPxVec3(localAnchor + DSMath::Vector3::UnitY * queryLift);
            auto hit              = API::Physics().Sweep(m_pShape->getGeometry(),
                                            bodyPose * localPose,
                                            System::Physics::ToVector3(bodyPose.q.rotate(physx::PxVec3(0, -1, 0))),
                                            restLength + queryLift,
                                            m_pRigidbody->GetActorHandle());
            if (hit)
            {
                hit->distance -= queryLift;
            }
            return hit;
        }

        /// <summary>
        /// 半径と幅を更新する内部関数
        /// </summary>
        void WheelCollider::CalulateShapeGeometry()
        {
            // 検索専用形状なので車体の慣性は変えない
            if (m_pShape)
            {
                m_pShape->setGeometry(physx::PxConvexCoreGeometry(physx::PxConvexCore::Cylinder(m_width, m_radius)));
            }
        }

        /// <summary>
        /// コライダーのローカル行列を計算する内部関数
        /// </summary>
        /// <returns>ローカル行列</returns>
        DSMath::Matrix WheelCollider::CalculateLocalMatrix() const
        {
            if (!m_pShape)
            {
                return DSMath::Matrix::Identity;
            }

            const auto pose = m_pShape->getLocalPose();
            return DSMath::Matrix::CreateFromQuaternion(System::Physics::ToQuaternion(pose.q))
                   * DSMath::Matrix::CreateTranslation(System::Physics::ToVector3(pose.p));
        }
    }  // namespace Component
}  // namespace Game
