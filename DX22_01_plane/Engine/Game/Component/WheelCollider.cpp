//インクルード=================================================
#include "WheelCollider.h"

#include <array>
#include <cmath>
#include <cooking/PxCooking.h>

#include "Rigidbody.h"

// API
#include "engine/api/PhysicsManagerAPI.h"

namespace Game
{
    namespace Component
    {
        namespace
        {
            constexpr physx::PxU32 WHEEL_SEGMENT_COUNT = 32;
            constexpr float TWO_PI                     = 6.28318530717958647692f;

            /// <summary>
            /// 全幅1・半径1の車輪を32角柱の凸メッシュとして生成する
            /// 戻り値の生成側参照は呼び出し元でreleaseする。
            /// </summary>
            physx::PxConvexMesh* CreateUnitWheelMesh()
            {
                std::array<physx::PxVec3, WHEEL_SEGMENT_COUNT * 2> vertices;

                for (physx::PxU32 i = 0; i < WHEEL_SEGMENT_COUNT; ++i)
                {
                    const float angle = TWO_PI * static_cast<float>(i) / static_cast<float>(WHEEL_SEGMENT_COUNT);
                    const float y     = std::cos(angle);
                    const float z     = std::sin(angle);

                    vertices[i]                       = physx::PxVec3(-0.5f, y, z);
                    vertices[i + WHEEL_SEGMENT_COUNT] = physx::PxVec3(0.5f, y, z);
                }

                physx::PxConvexMeshDesc desc;
                desc.points.count  = static_cast<physx::PxU32>(vertices.size());
                desc.points.stride = sizeof(physx::PxVec3);
                desc.points.data   = vertices.data();
                desc.flags         = physx::PxConvexFlag::eCOMPUTE_CONVEX;

                // PhysX 5の即時Cooking APIを使用する。
                // 物理システムの初期化後に呼ばれることを前提とする。
                physx::PxPhysics& physics = PxGetPhysics();
                const physx::PxCookingParams params(physics.getTolerancesScale());
                return PxCreateConvexMesh(params, desc, physics.getPhysicsInsertionCallback());
            }
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        WheelCollider::WheelCollider() :
            Collider(Type::Wheel, false),
            m_radius(0.5f),
            m_width(0.3f)
        {}

        /// <summary>
        /// 必要なコンポーネントの追加とジオメトリの生成
        /// </summary>
        void WheelCollider::Initialize()
        {
            Collider::Initialize();

            if (!m_pRigidbody || !m_pxMaterial)
            {
                return;
            }

            physx::PxConvexMesh* mesh = CreateUnitWheelMesh();
            if (!mesh)
            {
                return;
            }

            // 単位メッシュの全幅は1、半径は1。X方向に全幅、YZ方向に半径を適用する。
            const physx::PxMeshScale scale(physx::PxVec3(m_width, m_radius, m_radius));
            const physx::PxConvexMeshGeometry geometry(mesh, scale);
            m_pxShape = API::Physics().CreateShape(geometry, *m_pxMaterial, true);

            // 成功時はShapeがメッシュの参照を保持する。生成側の参照はここで解放する。
            // Shape生成に失敗した場合も、メッシュを残さない。
            mesh->release();

            if (!m_pxShape)
            {
                return;
            }

            SetTrigger(false);
            SetCenterOffset({0.0f, 0.0f, 0.0f});

            // 同じ車体へ判定用Shapeをアタッチする。通常接触と質量・慣性の計算には含まれない。
            if (!AttachShape())
            {
                m_pxShape->userData = nullptr;
                m_pxShape->release();
                m_pxShape = nullptr;
            }
        }

        /// <summary>
        /// 指定したローカル中心位置に配置したコライダー形状を、ワールド方向へスイープして衝突を検出します。
        /// </summary>
        /// <param name="localCenter">リジッドボディのローカル座標系におけるスイープ開始位置の中心。</param>
        /// <param name="worldDirection">ワールド座標系におけるスイープ方向。</param>
        /// <param name="maxDistance">スイープする最大距離。</param>
        /// <param name="minNormalDot">衝突面の法線による判定に使用する内積の下限値。</param>
        /// <returns>
        /// 衝突を検出した場合はヒット情報。衝突がない場合、またはスイープを実行できない場合は std::nullopt。
        /// </returns>
        std::optional<System::Physics::SweepHit> WheelCollider::Sweep(
            const DirectX::SimpleMath::Vector3& localCenter,
            const DirectX::SimpleMath::Vector3& worldDirection,
            float maxDistance,
            float minNormalDot) const
        {
            if (!m_pxShape || !m_pRigidbody || !IsActiveInHierarchy() || IsTrigger())
            {
                return std::nullopt;
            }
            const auto* actor = m_pxShape->getActor();
            if (!actor)
            {
                return std::nullopt;
            }

            auto localPose       = m_pxShape->getLocalPose();
            localPose.p          = physx::PxVec3(localCenter.x, localCenter.y, localCenter.z);
            const auto& geometry = m_pxShape->getGeometry();
            return API::Physics().Sweep(geometry,
                                        actor->getGlobalPose() * localPose,
                                        worldDirection,
                                        maxDistance,
                                        m_pRigidbody->GetActorHandle(),
                                        minNormalDot);
        }

        /// <summary>
        /// メッシュを再生成せず、形状のスケールを更新する内部関数
        /// </summary>
        void WheelCollider::CalulateShapeGeometry()
        {
            if (!m_pxShape)
            {
                return;
            }

            const physx::PxGeometryHolder holder = m_pxShape->getGeometry();
            physx::PxConvexMeshGeometry geometry = holder.convexMesh();
            geometry.scale                       = physx::PxMeshScale(physx::PxVec3(m_width, m_radius, m_radius));
            m_pxShape->setGeometry(geometry);
        }
    }  // namespace Component
}  // namespace Game
