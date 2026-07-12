//インクルード=================================================
#include "PhysicsManager.h"

// API
#include "engine/api/TimerAPI.h"

namespace Game
{
    namespace Physics
    {
        namespace
        {
            physx::PxFilterFlags CollisionFilterShader(physx::PxFilterObjectAttributes attributes0,
                                                       physx::PxFilterData filterData0,
                                                       physx::PxFilterObjectAttributes attributes1,
                                                       physx::PxFilterData filterData1,
                                                       physx::PxPairFlags& pairFlags,
                                                       const void* constantBlock,
                                                       physx::PxU32 constantBlockSize)
            {
                if (physx::PxFilterObjectIsTrigger(attributes0) || physx::PxFilterObjectIsTrigger(attributes1))
                {
                    pairFlags = physx::PxPairFlag::eTRIGGER_DEFAULT;
                    return physx::PxFilterFlag::eDEFAULT;
                }

                pairFlags = physx::PxPairFlag::eCONTACT_DEFAULT;
                pairFlags |= physx::PxPairFlag::eNOTIFY_TOUCH_FOUND;
                return physx::PxFilterFlag::eDEFAULT;
            }
        }  // namespace

        void PhysicsManager::OnAwake()
        {
            // --- PhysXの初期化 ---
            m_foundation = PxCreateFoundation(PX_PHYSICS_VERSION, m_allocator, m_errorCallback);

            // PVD(Visual Debugger)は一旦なしでPhysicsを構築
            m_physics = PxCreatePhysics(PX_PHYSICS_VERSION, *m_foundation, physx::PxTolerancesScale(), true);

            // シーン（物理空間）の設定
            physx::PxSceneDesc sceneDesc(m_physics->getTolerancesScale());
            sceneDesc.gravity                 = physx::PxVec3(0.0f, -9.81f, 0.0f);       // 重力
            m_dispatcher                      = physx::PxDefaultCpuDispatcherCreate(1);  // 1スレッド
            sceneDesc.cpuDispatcher           = m_dispatcher;
            sceneDesc.filterShader            = CollisionFilterShader;
            sceneDesc.simulationEventCallback = &m_eventCallback;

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

        void PhysicsManager::Step()
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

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