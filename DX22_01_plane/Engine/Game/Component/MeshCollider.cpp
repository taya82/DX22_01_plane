//インクルード=================================================
#include "MeshCollider.h"

#include <PxPhysicsAPI.h>
#include <cmath>
#include <utility>

#include "Rigidbody.h"
#include "engine/api/PhysicsManagerAPI.h"
#include "engine/system/debug/Logger.h"
#include "engine/system/physics/CollisionMesh.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="owner">所有者</param>
        MeshCollider::MeshCollider(Game::Object::GameObject& owner) :
            Collider(owner, Type::Mesh)
        {}

        /// <summary>
        /// 破棄時の処理
        /// </summary>
        void MeshCollider::OnDestroy()
        {
            Collider::OnDestroy();
            m_mesh.reset();
        }

        /// <summary>
        /// メッシュを設定する
        /// </summary>
        /// <param name="mesh">設定するメッシュ</param>
        /// <returns>設定が成功したかどうか</returns>
        bool MeshCollider::SetMesh(std::shared_ptr<const System::Physics::CollisionMesh> mesh)
        {
            if (IsPendingDestroy() || !mesh || !mesh->GetNativeMesh() || !m_pMaterial || !m_pRigidbody || !m_pRigidbody->IsKinematic())
            {
                System::Debug::Logger::Error("MeshCollider::SetMesh requires a collision mesh and a Kinematic Rigidbody");
                return false;
            }

            if (mesh == m_mesh && m_pShape)
            {
                return true;
            }

            auto physics = API::Physics().GetPhysics();
            if (!physics)
            {
                return false;
            }

            // CollisionMeshから借用した形状を使う。ShapeはColliderごとに作成する。
            const physx::PxMeshScale scale(physx::PxVec3(m_scale.x, m_scale.y, m_scale.z));
            const physx::PxTriangleMeshGeometry geometry(mesh->GetNativeMesh().get(), scale);
            System::Physics::PxUniquePtr<physx::PxShape> candidate(physics->createShape(geometry, *m_pMaterial, true));

            if (!candidate)
            {
                return false;
            }

            const auto offset = GetCenterOffset();
            candidate->setLocalPose(physx::PxTransform(physx::PxVec3(offset.x, offset.y, offset.z)));
            candidate->setFlag(physx::PxShapeFlag::eSIMULATION_SHAPE, IsActiveInHierarchy());
            candidate->setFlag(physx::PxShapeFlag::eSCENE_QUERY_SHAPE, IsActiveInHierarchy());
            candidate->userData = static_cast<System::Physics::IPhysicsEventReceiver*>(this);

            if (!m_pRigidbody->AttachShape(*candidate))
            {
                return false;
            }

            // 新Shapeの接続成功後に旧Shapeを解放する。失敗時は元の形状を維持する。
            if (m_pShape)
            {
                m_pShape->userData = nullptr;
                if (auto actor = m_pShape->getActor())
                {
                    actor->detachShape(*m_pShape);
                }
            }

            m_pShape = std::move(candidate);
            m_mesh   = std::move(mesh);
            return true;
        }

        /// <summary>
        /// スケールを設定する
        /// </summary>
        /// <param name="scale">設定するスケール</param>
        /// <returns>設定が成功したかどうか</returns>
        bool MeshCollider::SetScale(const DirectX::SimpleMath::Vector3& scale)
        {
            if (!std::isfinite(scale.x) || !std::isfinite(scale.y) || !std::isfinite(scale.z) || scale.x <= 0.0f || scale.y <= 0.0f || scale.z <= 0.0f
                || !physx::PxMeshScale(physx::PxVec3(scale.x, scale.y, scale.z)).isValidForTriangleMesh())
            {
                return false;
            }

            m_scale = scale;
            CalulateShapeGeometry();
            return true;
        }

        /// <summary>
        /// Shapeのジオメトリを再計算する内部関数
        /// </summary>
        void MeshCollider::CalulateShapeGeometry()
        {
            if (m_pShape && m_mesh)
            {
                const physx::PxMeshScale scale(physx::PxVec3(m_scale.x, m_scale.y, m_scale.z));
                const physx::PxTriangleMeshGeometry geometry(m_mesh->GetNativeMesh().get(), scale);

                m_pShape->setGeometry(geometry);
            }
        }
    }  // namespace Component
}  // namespace Game
