//インクルード=================================================
#include "WheelCollider.h"

#include <array>
#include <cooking/PxCooking.h>
#include <numbers>

#include "Engine/API/PhysicsManagerAPI.h"
#include "Engine/Common/Math/MathTypes.h"
#include "Engine/System/Debug/Logger.h"
#include "Engine/System/Physics/PhysXMathConversion.h"
#include "Rigidbody.h"

#ifdef _DEBUG
    #include "Engine/System/Debug/Primitive.h"
#endif

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="owner">所属するゲームオブジェクト</param>
        WheelCollider::WheelCollider(Game::Object::GameObject& owner) :
            Collider(owner, true),
            m_radius(0.5f),
            m_width(0.3f)
        {}

        /// <summary>
        /// 32角柱の凸メッシュを生成し、接地検索専用のShapeとして車体へ接続する。
        /// </summary>
        void WheelCollider::OnAwake()
        {
            if (m_pShape)
            {
                return;
            }

            Collider::OnAwake();

            auto physics = API::Physics().GetPhysics();
            if (!physics || !m_pRigidbody || !m_pMaterial)
            {
                return;
            }

            // --- 基準形状の頂点を生成 ---
            // ConvexCore円柱の地形Sweepを避け、通常のConvexMeshの経路を使用する。
            // X軸を車軸とする幅1・半径1の32角柱。実寸は後段のScaleで反映する。
            constexpr size_t SEGMENTS = 32;
            std::array<physx::PxVec3, SEGMENTS * 2> points;

            for (size_t i = 0; i < SEGMENTS; ++i)
            {
                const float angle = 2.0f * std::numbers::pi_v<float> * static_cast<float>(i) / static_cast<float>(SEGMENTS);
                const float y     = std::cos(angle);
                const float z     = std::sin(angle);

                // 車軸の左右に同じ円周を配置する。真下にも頂点を持つ。
                points[i]            = physx::PxVec3(-0.5f, y, z);
                points[i + SEGMENTS] = physx::PxVec3(0.5f, y, z);
            }

            // --- 凸メッシュをCooking ---
            physx::PxConvexMeshDesc desc;
            desc.points.count  = static_cast<physx::PxU32>(points.size());
            desc.points.stride = sizeof(physx::PxVec3);
            desc.points.data   = points.data();
            desc.flags         = physx::PxConvexFlag::eCOMPUTE_CONVEX;

            physx::PxCookingParams params(physics->getTolerancesScale());
            System::Physics::PxUniquePtr<physx::PxConvexMesh> mesh(PxCreateConvexMesh(params, desc, physics->getPhysicsInsertionCallback()));

            if (!mesh)
            {
                System::Debug::Logger::Error("WheelCollider: cylinder convex mesh cooking failed");
                return;
            }

            // --- 実寸を反映してShapeを作成 ---
            // 検索専用なので通常の接触反応・質量には寄与しない。
            // 作成成功後はShapeがメッシュの参照を保持する。
            const physx::PxMeshScale scale(physx::PxVec3(m_width, m_radius, m_radius));
            const physx::PxConvexMeshGeometry geometry(mesh.get(), scale);

            m_pShape.reset(physics->createShape(geometry, *m_pMaterial, true, physx::PxShapeFlag::eSCENE_QUERY_SHAPE));

            if (m_pShape && !AttachShape(*m_pShape))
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
        std::optional<System::Physics::SweepHit> WheelCollider::SweepGround(const Common::Math::Vector3& localAnchor, float restLength) const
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
            localPose.p           = System::Physics::ToPxVec3(localAnchor + Common::Math::Vector3::UnitY * queryLift);

            // Shapeと同じ凸メッシュで検索する。getGeometry()はコピーせず参照で扱う。
            const physx::PxGeometry& geometry = m_pShape->getGeometry();
            const auto direction              = System::Physics::ToVector3(bodyPose.q.rotate(physx::PxVec3(0, -1, 0)));

            auto hit = API::Physics().Sweep(geometry, bodyPose * localPose, direction, restLength + queryLift, m_pRigidbody->GetActorHandle());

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
            if (!m_pShape)
            {
                return;
            }

            // 基底型PxGeometryは直接コピーできないため、Holderから具体的な型を取り出す。
            physx::PxGeometryHolder holder(m_pShape->getGeometry());
            auto geometry = holder.convexMesh();

            // 基準形状は維持し、寸法だけ変更する。再Cookingや車体の慣性更新は不要。
            geometry.scale = physx::PxMeshScale(physx::PxVec3(m_width, m_radius, m_radius));
            m_pShape->setGeometry(geometry);
        }

        /// <summary>
        /// コライダーのローカル行列を計算する内部関数
        /// </summary>
        /// <returns>ローカル行列</returns>
        Common::Math::Matrix WheelCollider::CalculateLocalMatrix() const
        {
            if (!m_pShape)
            {
                return Common::Math::Matrix::Identity;
            }

            const auto pose = m_pShape->getLocalPose();
            return Common::Math::Matrix::CreateFromQuaternion(System::Physics::ToQuaternion(pose.q))
                   * Common::Math::Matrix::CreateTranslation(System::Physics::ToVector3(pose.p));
        }

#ifdef _DEBUG
        /// <summary>
        /// 基準の32角柱に車輪の幅と半径を適用してワイヤーを描画する。
        /// </summary>
        /// <param name="geometry">PhysXが保持する形状</param>
        /// <param name="pose">形状のワールド姿勢</param>
        void WheelCollider::DrawDebugShape(const physx::PxGeometryHolder& geometry, const physx::PxTransform& pose) const
        {
            if (geometry.getType() != physx::PxGeometryType::eCONVEXMESH)
            {
                return;
            }

            SetDebugDrawState(System::Physics::ToVector3(geometry.convexMesh().scale.scale), pose);
            System::Debug::Primitive::DrawWireWheel(false);
        }
#endif
    }  // namespace Component
}  // namespace Game
