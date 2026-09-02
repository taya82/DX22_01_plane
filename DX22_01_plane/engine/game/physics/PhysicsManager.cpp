//インクルード=================================================
#include "PhysicsManager.h"

#include <cmath>
#include <vector>

// API
#include "engine/api/TimerAPI.h"

namespace Game
{
    namespace Physics
    {
        namespace
        {
            /// <summary>
            /// レイキャストクエリのフィルター
            /// </summary>
            class RaycastQueryFilter final : public physx::PxQueryFilterCallback
            {
            private:
                const physx::PxRigidActor* m_ignoredActor;

            public:
                explicit RaycastQueryFilter(const physx::PxRigidActor* ignoredActor) :
                    m_ignoredActor(ignoredActor)
                {}

                physx::PxQueryHitType::Enum preFilter(
                    const physx::PxFilterData&,
                    const physx::PxShape* shape,
                    const physx::PxRigidActor* actor,
                    physx::PxHitFlags&) override
                {
                    if (actor == m_ignoredActor)
                    {
                        return physx::PxQueryHitType::eNONE;
                    }

                    if (shape && (shape->getFlags() & physx::PxShapeFlag::eTRIGGER_SHAPE))
                    {
                        return physx::PxQueryHitType::eNONE;
                    }

                    return physx::PxQueryHitType::eBLOCK;
                }

                physx::PxQueryHitType::Enum postFilter(
                    const physx::PxFilterData&,
                    const physx::PxQueryHit&,
                    const physx::PxShape*,
                    const physx::PxRigidActor*) override
                {
                    return physx::PxQueryHitType::eBLOCK;
                }
            };

            /// <summary>
            /// 衝突フィルターシェーダー
            /// </summary>
            /// <param name="attributes0">オブジェクト0の属性</param>
            /// <param name="filterData0">オブジェクト0のフィルターデータ</param>
            /// <param name="attributes1">オブジェクト1の属性</param>
            /// <param name="filterData1">オブジェクト1のフィルターデータ</param>
            /// <param name="pairFlags">ペアフラグ</param>
            /// <param name="constantBlock">定数ブロック</param>
            /// <param name="constantBlockSize">定数ブロックのサイズ</param>
            /// <returns>フィルターフラグ</returns>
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

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        PhysicsManager::PhysicsManager() :
            m_foundation(nullptr),
            m_physics(nullptr),
            m_dispatcher(nullptr),
            m_scene(nullptr)
        {}

        /// <summary>
        /// PhysXの初期化処理
        /// </summary>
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

        /// <summary>
        /// PhysXの解放処理
        /// </summary>
        void PhysicsManager::OnDispose()
        {
            m_resultReceivers.clear();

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

        /// <summary>
        /// 固定タイムステップで物理シミュレーションを1回進める
        /// </summary>
        void PhysicsManager::Step()
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            if (m_scene)
            {
                // シミュレーションを進める
                m_scene->simulate(Utility::Timer::FIXED_DELTA_TIME);

                // 計算が完了するのを待つ
                m_scene->fetchResults(true);

                const std::vector<IPhysicsResultReceiver*> receivers(m_resultReceivers.begin(),
                                                                      m_resultReceivers.end());
                for (IPhysicsResultReceiver* receiver : receivers)
                {
                    if (receiver && m_resultReceivers.contains(receiver))
                    {
                        receiver->ApplyPhysicsResult();
                    }
                }
            }
        }

        /// <summary>
        /// 物理シミュレーション結果の受信対象を登録する
        /// </summary>
        /// <param name="receiver">登録する受信対象</param>
        void PhysicsManager::RegisterResultReceiver(IPhysicsResultReceiver* receiver)
        {
            if (!receiver)
            {
                return;
            }

            std::lock_guard<std::recursive_mutex> lock(m_mtx);
            m_resultReceivers.emplace(receiver);
        }

        /// <summary>
        /// 物理シミュレーション結果の受信対象を解除する
        /// </summary>
        /// <param name="receiver">解除する受信対象</param>
        void PhysicsManager::UnregisterResultReceiver(IPhysicsResultReceiver* receiver)
        {
            if (!receiver)
            {
                return;
            }

            std::lock_guard<std::recursive_mutex> lock(m_mtx);
            m_resultReceivers.erase(receiver);
        }

        /// <summary>
        /// シーン内へレイを飛ばし、最も近い接触結果を取得する
        /// </summary>
        /// <param name="origin">レイの開始位置</param>
        /// <param name="direction">レイの方向（正規化されている必要があります）</param>
        /// <param name="maxDistance">レイの最大距離</param>
        /// <param name="ignoredActor">無視するアクター</param>
        /// <returns>最も近い接触結果、接触がなければstd::nullopt</returns>
        std::optional<RaycastHit> PhysicsManager::Raycast(
            const DirectX::SimpleMath::Vector3& origin,
            const DirectX::SimpleMath::Vector3& direction,
            float maxDistance,
            const physx::PxRigidActor* ignoredActor) const
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            if (!m_scene || !std::isfinite(maxDistance) || maxDistance <= 0.0f)
            {
                return std::nullopt;
            }

            physx::PxVec3 unitDirection(direction.x, direction.y, direction.z);
            if (unitDirection.magnitudeSquared() <= 0.000001f)
            {
                return std::nullopt;
            }
            unitDirection.normalize();

            const physx::PxVec3 rayOrigin(origin.x, origin.y, origin.z);
            physx::PxRaycastBuffer hitBuffer;
            RaycastQueryFilter queryFilter(ignoredActor);
            physx::PxQueryFilterData filterData;
            filterData.flags |= physx::PxQueryFlag::ePREFILTER;

            const physx::PxHitFlags hitFlags =
                physx::PxHitFlag::ePOSITION |
                physx::PxHitFlag::eNORMAL;

            if (!m_scene->raycast(
                    rayOrigin,
                    unitDirection,
                    maxDistance,
                    hitBuffer,
                    hitFlags,
                    filterData,
                    &queryFilter) ||
                !hitBuffer.hasBlock)
            {
                return std::nullopt;
            }

            const physx::PxRaycastHit& hit = hitBuffer.block;

            RaycastHit result;
            result.position = DirectX::SimpleMath::Vector3(hit.position.x, hit.position.y, hit.position.z);
            result.normal   = DirectX::SimpleMath::Vector3(hit.normal.x, hit.normal.y, hit.normal.z);
            result.distance = hit.distance;
            return result;
        }
    }  // namespace Physics
}  // namespace Game
