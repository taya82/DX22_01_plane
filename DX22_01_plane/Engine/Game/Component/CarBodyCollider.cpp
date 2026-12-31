//インクルード=================================================
#include "CarBodyCollider.h"

#include <PxPhysicsAPI.h>
#include <array>
#include <cooking/PxCooking.h>

#include "Engine/API/PhysicsManagerAPI.h"
#include "Engine/System/Debug/Logger.h"
#include "Rigidbody.h"

#ifdef _DEBUG
    #include "Engine/System/Debug/Primitive.h"
    #include "Engine/System/Physics/PhysXMathConversion.h"
    #include "Engine/System/Render/Pipeline.h"
#endif

namespace Game
{
    namespace Component
    {
        namespace
        {
            constexpr float HALF_HEIGHT = 1.05f;  // 車体中心から上端までの高さ [m]

            // 前後の斜面の水平距離と、端での底面の持ち上げ量 [m]
            constexpr float SLOPE_LENGTH = 1.6f;
            constexpr float SLOPE_HEIGHT = 0.9f;
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="owner">所属するゲームオブジェクト</param>
        CarBodyCollider::CarBodyCollider(Game::Object::GameObject& owner) :
            Collider(owner, Type::CarBody)
        {}

        /// <summary>
        /// 車体の凸メッシュを生成し、通常の衝突判定用のShapeとして接続する。
        /// </summary>
        void CarBodyCollider::OnAwake()
        {
            Collider::OnAwake();

            if (!m_pRigidbody || !m_pMaterial)
            {
                return;
            }

            CalulateShapeGeometry();
            if (m_pShape && !AttachShape(*m_pShape))
            {
                m_pShape.reset();
            }
        }

        /// <summary>
        /// 左右に同じ六角形の断面を配置し、車体の当たり判定を生成する。
        /// </summary>
        void CarBodyCollider::CalulateShapeGeometry()
        {
            auto physics = API::Physics().GetPhysics();
            if (!physics)
            {
                return;
            }

            // 中央の底面は水平のまま、前後の端に向かって持ち上げる。
            constexpr float BOTTOM_HALF_LENGTH = HALF_LENGTH - SLOPE_LENGTH;
            constexpr float END_HEIGHT         = -HALF_HEIGHT + SLOPE_HEIGHT;
            std::array<physx::PxVec3, 12> points;
            for (size_t i = 0; i < 2; ++i)
            {
                const float x       = i == 0 ? -HALF_WIDTH : HALF_WIDTH;
                const size_t offset = i * 6;
                points[offset]      = physx::PxVec3(x, HALF_HEIGHT, HALF_LENGTH);
                points[offset + 1]  = physx::PxVec3(x, END_HEIGHT, HALF_LENGTH);
                points[offset + 2]  = physx::PxVec3(x, -HALF_HEIGHT, BOTTOM_HALF_LENGTH);
                points[offset + 3]  = physx::PxVec3(x, -HALF_HEIGHT, -BOTTOM_HALF_LENGTH);
                points[offset + 4]  = physx::PxVec3(x, END_HEIGHT, -HALF_LENGTH);
                points[offset + 5]  = physx::PxVec3(x, HALF_HEIGHT, -HALF_LENGTH);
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
                System::Debug::Logger::Error("CarBodyCollider: convex mesh cooking failed");
                return;
            }

            const physx::PxConvexMeshGeometry geometry(mesh.get());
            m_pShape.reset(physics->createShape(geometry, *m_pMaterial, true));
        }

#ifdef _DEBUG
        /// <summary>
        /// 車体の凸メッシュから各面の辺を取り出して描画する。
        /// </summary>
        /// <param name="geometry">PhysXが保持する形状</param>
        /// <param name="pose">形状のワールド姿勢</param>
        void CarBodyCollider::DrawDebugShape(const physx::PxGeometryHolder& geometry, const physx::PxTransform& pose) const
        {
            if (geometry.getType() != physx::PxGeometryType::eCONVEXMESH)
            {
                return;
            }

            SetDebugDrawState(System::Physics::ToVector3(geometry.convexMesh().scale.scale), pose);

            const auto* mesh     = geometry.convexMesh().convexMesh;
            const auto* vertices = mesh->getVertices();
            const auto* indices  = mesh->getIndexBuffer();
            for (physx::PxU32 i = 0; i < mesh->getNbPolygons(); ++i)
            {
                physx::PxHullPolygon polygon;
                if (!mesh->getPolygonData(i, polygon))
                {
                    continue;
                }

                // 隣接面では辺の向きが逆になるため、片側の面からだけ描画する。
                const auto* face = indices + polygon.mIndexBase;
                for (physx::PxU32 j = 0; j < polygon.mNbVerts; ++j)
                {
                    const auto start = face[j];
                    const auto end   = face[(j + 1) % polygon.mNbVerts];
                    if (start < end)
                    {
                        System::Debug::Primitive::AddLine(System::Physics::ToVector3(vertices[start]), System::Physics::ToVector3(vertices[end]));
                    }
                }
            }

            System::Render::SetDepthEnable(false);
            System::Debug::Primitive::DrawLines();
            System::Render::SetDepthEnable(true);
        }
#endif
    }  // namespace Component
}  // namespace Game
