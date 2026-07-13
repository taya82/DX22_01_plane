#pragma once

#include <PxPhysicsAPI.h>
#include <mutex>
#include <unordered_set>

#include "IPhysicsResultReceiver.h"
#include "PhysicsEventCallback.h"
#include "engine/common/Singleton.h"

namespace Game
{
    namespace Physics
    {
        /// <summary>
        /// 当たり判定を統括するクラス
        /// </summary>
        class PhysicsManager : public Common::Singleton<PhysicsManager>
        {
            friend class Common::Singleton<PhysicsManager>;

        private:
            physx::PxDefaultAllocator m_allocator;
            physx::PxDefaultErrorCallback m_errorCallback;
            physx::PxFoundation* m_foundation;
            physx::PxPhysics* m_physics;
            physx::PxDefaultCpuDispatcher* m_dispatcher;
            physx::PxScene* m_scene;
            PhysicsEventCallback m_eventCallback;
            std::unordered_set<IPhysicsResultReceiver*> m_resultReceivers;

            mutable std::recursive_mutex m_mtx;

        private:
            PhysicsManager();
            ~PhysicsManager() = default;

        public:
            void OnAwake();
            void OnDispose();

            void Step();

            void RegisterResultReceiver(IPhysicsResultReceiver* receiver);
            void UnregisterResultReceiver(IPhysicsResultReceiver* receiver);

        public:
            // --- ゲッター--

            [[nodiscard]] physx::PxPhysics* physics() const
            {
                return m_physics;
            }

            [[nodiscard]] physx::PxScene* scene() const
            {
                return m_scene;
            }
        };
    }  // namespace Physics
}  // namespace Game
