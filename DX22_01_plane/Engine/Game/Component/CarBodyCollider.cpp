//インクルード=================================================
#include "CarBodyCollider.h"

#include <PxPhysicsAPI.h>
#include <array>
#include <cooking/PxCooking.h>

#include "Engine/API/PhysicsManagerAPI.h"
#include "Engine/System/Debug/Logger.h"
#include "Rigidbody.h"

namespace Game
{
    namespace Component
    {
        namespace
        {
            // 車体の中心を基準とした当たり判定の寸法 [m]
            constexpr float HALF_WIDTH  = 2.0f;
            constexpr float HALF_HEIGHT = 1.05f;
            constexpr float HALF_LENGTH = 4.25f;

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
    }  // namespace Component
}  // namespace Game
