#pragma once

#include <PxPhysicsAPI.h>
#include <mutex>
#include <vector>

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
            physx::PxFoundation* m_foundation           = nullptr;
            physx::PxPhysics* m_physics                 = nullptr;
            physx::PxDefaultCpuDispatcher* m_dispatcher = nullptr;
            physx::PxScene* m_scene                     = nullptr;
            PhysicsEventCallback m_eventCallback;

            mutable std::recursive_mutex m_mtx;

        private:
            PhysicsManager()  = default;
            ~PhysicsManager() = default;

        public:
            void OnAwake();
            void OnDispose();

            // 固定タイムステップで物理シミュレーションを1回進める
            void Step();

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