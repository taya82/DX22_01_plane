//インクルード=================================================
#include "PhysicsManager.h"

// API
#include "engine/api/TimerAPI.h"

namespace Game
{
    namespace Physics
    {
        void PhysicsManager::OnAwake()
        {
            // --- PhysXの初期化 ---
            m_foundation = PxCreateFoundation(PX_PHYSICS_VERSION, m_allocator, m_errorCallback);

            // PVD(Visual Debugger)は一旦なしでPhysicsを構築
            m_physics = PxCreatePhysics(PX_PHYSICS_VERSION, *m_foundation, physx::PxTolerancesScale(), true);

            // シーン（物理空間）の設定
            physx::PxSceneDesc sceneDesc(m_physics->getTolerancesScale());
            sceneDesc.gravity       = physx::PxVec3(0.0f, -9.81f, 0.0f);       // 重力
            m_dispatcher            = physx::PxDefaultCpuDispatcherCreate(1);  // 1スレッド
            sceneDesc.cpuDispatcher = m_dispatcher;
            sceneDesc.filterShader  = physx::PxDefaultSimulationFilterShader;  // デフォルトの衝突判定

            // シーン作成
            m_scene = m_physics->createScene(sceneDesc);
        }

        void PhysicsManager::OnDispose()
        {
            // --- PhysXの解放（作成と逆順） ---
            if (m_scene)
            {
                m_scene->release();
                m_scene = nullptr;
            }
            if (m_dispatcher)
            {
                m_dispatcher->release();
                m_dispatcher = nullptr;
            }
            if (m_physics)
            {
                m_physics->release();
                m_physics = nullptr;
            }
            if (m_foundation)
            {
                m_foundation->release();
                m_foundation = nullptr;
            }
        }

        void PhysicsManager::Update(int fixedUpdateCount)
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            for (int i = 0; i < fixedUpdateCount; ++i)
            {
                FixedUpdate();
            }
        }

        void PhysicsManager::FixedUpdate()
        {
            if (m_scene)
            {
                // シミュレーションを進める
                m_scene->simulate(Utility::Timer::FIXED_DELTA_TIME);

                // 計算が完了するのを待つ
                m_scene->fetchResults(true);
            }
        }
    }  // namespace Physics
}  // namespace Game