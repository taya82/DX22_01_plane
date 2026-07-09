#pragma once

#include <PxPhysicsAPI.h>
#include <mutex>
#include <vector>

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

            mutable std::recursive_mutex m_mtx;

        private:
            PhysicsManager()  = default;
            ~PhysicsManager() = default;

            // 固定タイムステップで実際に走る物理処理
            void FixedUpdate();

        public:
            void OnAwake();
            void OnDispose();

            void Update(int fixedUpdateCount = 0);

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