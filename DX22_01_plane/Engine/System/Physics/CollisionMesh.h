#pragma once

#include <my/observer_ptr.h>

#include "Engine/Common/Noncopyable.h"
#include "PxUniquePtr.h"

namespace physx
{
    class PxTriangleMesh;
}

namespace System
{
    namespace Physics
    {
        class PhysicsManager;

        /// <summary>
        /// Cooking済みの三角形メッシュを所有する
        /// </summary>
        class CollisionMesh : private Common::NonCopyable
        {
        public:
            /// <summary>
            /// PhysicsManagerだけが生成できる鍵
            /// </summary>
            class PassKey
            {
                friend class PhysicsManager;

            private:
                explicit PassKey() = default;
            };

        public:
            CollisionMesh(PassKey, PxUniquePtr<physx::PxTriangleMesh> mesh);
            ~CollisionMesh();

        public:
            // --- ゲッター ---

            [[nodiscard]] my::observer_ptr<physx::PxTriangleMesh> GetNativeMesh() const
            {
                return m_mesh.get();
            }

        private:
            PxUniquePtr<physx::PxTriangleMesh> m_mesh;
        };
    }  // namespace Physics
}  // namespace System
