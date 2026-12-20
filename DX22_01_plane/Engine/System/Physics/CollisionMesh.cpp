//インクルード=================================================
#include "CollisionMesh.h"

#include <PxPhysicsAPI.h>
#include <utility>

namespace System
{
    namespace Physics
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="mesh">メッシュ</param>
        CollisionMesh::CollisionMesh(PassKey, PxUniquePtr<physx::PxTriangleMesh> mesh) :
            m_mesh(std::move(mesh))
        {}

        /// <summary>
        /// デフォルトデストラクタ
        /// </summary>
        CollisionMesh::~CollisionMesh() = default;
    }  // namespace Physics
}  // namespace System
