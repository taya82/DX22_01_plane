#pragma once

#include <my/observer_ptr.h>

namespace physx
{
    class PxRigidActor;
}

namespace System
{
    namespace Physics
    {
        class PhysicsManager;

        /// <summary>
        /// 物理アクターのハンドル
        /// </summary>
        class PhysicsActorHandle
        {
            friend class PhysicsManager;

        public:
            PhysicsActorHandle() = default;

            explicit PhysicsActorHandle(my::observer_ptr<physx::PxRigidActor> actor) :
                m_pActor(actor)
            {}

            /// <summary>
            /// 物理アクターが有効かどうかを取得する
            /// </summary>
            /// <returns>有効な場合はtrue、無効な場合はfalseを返す</returns>
            [[nodiscard]] bool IsValid() const
            {
                return m_pActor != nullptr;
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] my::observer_ptr<physx::PxRigidActor> GetActor() const
            {
                return m_pActor;
            }

        private:
            my::observer_ptr<physx::PxRigidActor> m_pActor = nullptr;
        };
    }  // namespace Physics
}  // namespace System
