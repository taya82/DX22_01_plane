#pragma once

namespace physx
{
    class PxRigidActor;
}

namespace Game::Component
{
    class Rigidbody;
}

namespace Game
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
            friend class Game::Component::Rigidbody;

        public:
            PhysicsActorHandle() = default;

            /// <summary>
            /// 物理アクターが有効かどうかを取得する
            /// </summary>
            /// <returns>有効な場合はtrue、無効な場合はfalseを返す</returns>
            [[nodiscard]] bool IsValid() const
            {
                return m_actor != nullptr;
            }

        private:
            explicit PhysicsActorHandle(const physx::PxRigidActor* actor) :
                m_actor(actor)
            {}

            const physx::PxRigidActor* m_actor = nullptr;
        };
    }  // namespace Physics
}  // namespace Game