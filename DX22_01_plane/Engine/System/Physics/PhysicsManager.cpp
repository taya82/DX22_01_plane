//インクルード=================================================
#include "PhysicsManager.h"

#include <PxPhysicsAPI.h>
#include <cmath>
#include <extensions/PxDeformableVolumeExt.h>
#include <vector>

// API
#include "engine/api/TimerAPI.h"

namespace System
{
    namespace Physics
    {
        namespace
        {
            // レイキャストでは自分自身とトリガーを除外する。
            class SceneQueryFilter : public physx::PxQueryFilterCallback
            {
            public:
                explicit SceneQueryFilter(my::observer_ptr<const physx::PxRigidActor> actor) :
                    m_pIgnoredActor(actor.get())
                {}

                physx::PxQueryHitType::Enum preFilter(const physx::PxFilterData&,
                                                      const physx::PxShape* shape,
                                                      const physx::PxRigidActor* actor,
                                                      physx::PxHitFlags&) override
                {
                    return actor == m_pIgnoredActor
                                   || (shape && (shape->getFlags() & physx::PxShapeFlag::eTRIGGER_SHAPE))
                               ? physx::PxQueryHitType::eNONE
                               : physx::PxQueryHitType::eBLOCK;
                }

                physx::PxQueryHitType::Enum postFilter(const physx::PxFilterData&,
                                                       const physx::PxQueryHit&,
                                                       const physx::PxShape*,
                                                       const physx::PxRigidActor*) override
                {
                    return physx::PxQueryHitType::eBLOCK;
                }

            private:
                const physx::PxRigidActor* m_pIgnoredActor;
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
                pairFlags |= physx::PxPairFlag::eNOTIFY_TOUCH_FOUND | physx::PxPairFlag::eNOTIFY_TOUCH_PERSISTS
                             | physx::PxPairFlag::eNOTIFY_TOUCH_LOST | physx::PxPairFlag::eNOTIFY_CONTACT_POINTS;
                return physx::PxFilterFlag::eDEFAULT;
            }
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        PhysicsManager::PhysicsManager() :
            m_pFoundation(nullptr),
            m_pPhysics(nullptr),
            m_pDispatcher(nullptr),
            m_pScene(nullptr),
            m_pCudaContextManager(nullptr)
        {}

        /// <summary>
        /// PhysXの初期化処理
        /// </summary>
        void PhysicsManager::OnAwake(bool useGPU)
        {
            if (m_pFoundation)
            {
                return;
            }
            // --- PhysXの初期化 ---
            m_pFoundation = PxCreateFoundation(PX_PHYSICS_VERSION, m_allocator, m_errorCallback);
            if (!m_pFoundation)
            {
                return;
            }

            // PVD(Visual Debugger)は一旦なしでPhysicsを構築
            m_pPhysics = PxCreatePhysics(PX_PHYSICS_VERSION, *m_pFoundation, physx::PxTolerancesScale(), true);
            if (!m_pPhysics)
            {
                OnDispose();
                return;
            }

            // GPUを利用する場合はCUDAコンテキストマネージャを作成する
            if (useGPU)
            {
                const physx::PxCudaContextManagerDesc cudaDesc;
                m_pCudaContextManager = PxCreateCudaContextManager(*m_pFoundation, cudaDesc, PxGetProfilerCallback());
                if (m_pCudaContextManager && !m_pCudaContextManager->contextIsValid())
                {
                    m_pCudaContextManager->release();
                    m_pCudaContextManager = nullptr;
                }
            }

            // シーン（物理空間）の設定
            physx::PxSceneDesc sceneDesc(m_pPhysics->getTolerancesScale());
            sceneDesc.gravity                 = physx::PxVec3(0.0f, -9.81f, 0.0f);       // 重力
            m_pDispatcher                     = physx::PxDefaultCpuDispatcherCreate(1);  // 1スレッド
            sceneDesc.cpuDispatcher           = m_pDispatcher;
            sceneDesc.filterShader            = CollisionFilterShader;
            sceneDesc.simulationEventCallback = &m_eventCallback;

            // GPUを利用する場合はGPUシミュレーションを有効化する
            if (m_pCudaContextManager)
            {
                sceneDesc.cudaContextManager = m_pCudaContextManager;
                sceneDesc.flags |= physx::PxSceneFlag::eENABLE_GPU_DYNAMICS | physx::PxSceneFlag::eENABLE_PCM;
                sceneDesc.broadPhaseType = physx::PxBroadPhaseType::eGPU;
                sceneDesc.solverType     = physx::PxSolverType::eTGS;
            }

            // シーン作成
            m_pScene = m_pPhysics->createScene(sceneDesc);
            if (!m_pScene && m_pCudaContextManager)
            {
                // GPUシーンを作れない環境でも従来の剛体シミュレーションは利用できる。
                sceneDesc.cudaContextManager = nullptr;
                sceneDesc.flags.clear(physx::PxSceneFlag::eENABLE_GPU_DYNAMICS);
                sceneDesc.broadPhaseType = physx::PxBroadPhaseType::eABP;
                sceneDesc.solverType     = physx::PxSolverType::ePGS;
                m_pCudaContextManager->release();
                m_pCudaContextManager = nullptr;
                m_pScene              = m_pPhysics->createScene(sceneDesc);
            }
        }

        /// <summary>
        /// PhysXの解放処理
        /// </summary>
        void PhysicsManager::OnDispose()
        {
            m_resultReceivers.clear();

            // --- PhysXの解放（作成と逆順） ---
            if (m_pScene)
            {
                m_pScene->release();
                m_pScene = nullptr;
            }
            if (m_pDispatcher)
            {
                m_pDispatcher->release();
                m_pDispatcher = nullptr;
            }
            if (m_pPhysics)
            {
                m_pPhysics->release();
                m_pPhysics = nullptr;
            }
            if (m_pFoundation)
            {
                if (m_pCudaContextManager)
                {
                    m_pCudaContextManager->release();
                    m_pCudaContextManager = nullptr;
                }
                m_pFoundation->release();
                m_pFoundation = nullptr;
            }
        }

        /// <summary>
        /// 固定タイムステップで物理シミュレーションを1回進める
        /// </summary>
        void PhysicsManager::Step()
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            if (m_pScene)
            {
                // シミュレーションを進める
                m_pScene->simulate(Utility::Timer::FIXED_DELTA_TIME);

                // 計算が完了するのを待つ
                m_pScene->fetchResults(true);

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
        /// 現在のシーンでSoftbodyを利用できるかを返す
        /// </summary>
        bool PhysicsManager::IsSoftbodySupported() const
        {
            return m_pScene && m_pCudaContextManager
                   && (m_pScene->getFlags() & physx::PxSceneFlag::eENABLE_GPU_DYNAMICS);
        }

        physx::PxDeformableVolumeMesh* PhysicsManager::CreateSoftbodyMesh(const physx::PxSimpleTriangleMesh& surface,
                                                                          physx::PxU32 resolution)
        {
            if (!m_pPhysics || !surface.isValid() || resolution == 0 || resolution > 128)
            {
                return nullptr;
            }
            physx::PxCookingParams params(m_pPhysics->getTolerancesScale());
            params.buildGPUData = true;
            return physx::PxDeformableVolumeExt::createDeformableVolumeMesh(params,
                                                                            surface,
                                                                            resolution,
                                                                            m_pPhysics->getPhysicsInsertionCallback());
        }

        physx::PxDeformableVolumeMaterial* PhysicsManager::CreateSoftbodyMaterial(float youngsModulus,
                                                                                  float poissonsRatio,
                                                                                  float dynamicFriction)
        {
            return m_pPhysics && std::isfinite(youngsModulus) && youngsModulus > 0.0f && std::isfinite(poissonsRatio)
                           && poissonsRatio >= 0.0f && poissonsRatio < 0.5f && std::isfinite(dynamicFriction)
                           && dynamicFriction >= 0.0f
                       ? m_pPhysics->createDeformableVolumeMaterial(youngsModulus, poissonsRatio, dynamicFriction)
                       : nullptr;
        }

        physx::PxDeformableVolume* PhysicsManager::CreateSoftbodyActor()
        {
            return IsSoftbodySupported() ? m_pPhysics->createDeformableVolume(*m_pCudaContextManager) : nullptr;
        }

        /// <summary>
        /// 指定した姿勢で動的剛体を生成する
        /// </summary>
        physx::PxRigidDynamic* PhysicsManager::CreateRigidDynamic(const physx::PxTransform& pose)
        {
            return m_pPhysics ? m_pPhysics->createRigidDynamic(pose) : nullptr;
        }

        /// <summary>
        ///
        /// </summary>
        /// <param name="actor0"></param>
        /// <param name="localPose0"></param>
        /// <param name="actor1"></param>
        /// <param name="localPose1"></param>
        /// <returns></returns>
        physx::PxD6Joint* PhysicsManager::CreateD6Joint(PhysicsActorHandle actor0,
                                                        const physx::PxTransform& localPose0,
                                                        PhysicsActorHandle actor1,
                                                        const physx::PxTransform& localPose1)
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);
            if (!m_pPhysics || !actor0.IsValid() || !actor1.IsValid() || actor0.m_pActor == actor1.m_pActor
                || !localPose0.isValid() || !localPose1.isValid())
            {
                return nullptr;
            }
            return physx::PxD6JointCreate(*m_pPhysics,
                                          actor0.m_pActor.get(),
                                          localPose0,
                                          actor1.m_pActor.get(),
                                          localPose1);
        }

        /// <summary>
        /// 指定した物理特性を持つマテリアルを生成する
        /// </summary>
        /// <param name="staticFriction">静止摩擦係数</param>
        /// <param name="dynamicFriction">動摩擦係数</param>
        /// <param name="restitution">反発係数</param>
        /// <returns>生成したマテリアル。生成できなかった場合はnullptr</returns>
        physx::PxMaterial* PhysicsManager::CreateMaterial(float staticFriction,
                                                          float dynamicFriction,
                                                          float restitution)
        {
            return m_pPhysics ? m_pPhysics->createMaterial(staticFriction, dynamicFriction, restitution) : nullptr;
        }

        /// <summary>
        /// 指定したジオメトリとマテリアルからShapeを生成する
        /// </summary>
        /// <param name="geometry">Shapeの形状を表すジオメトリ</param>
        /// <param name="material">Shapeに適用するマテリアル</param>
        /// <param name="isExclusive">
        /// 1つのアクターだけが所有できる排他的なShapeとして生成するかどうか
        /// </param>
        /// <returns>生成したShape。生成できなかった場合はnullptr</returns>
        physx::PxShape* PhysicsManager::CreateShape(const physx::PxGeometry& geometry,
                                                    physx::PxMaterial& material,
                                                    bool isExclusive)
        {
            return m_pPhysics ? m_pPhysics->createShape(geometry, material, isExclusive) : nullptr;
        }

        /// <summary>
        /// 物理シーンにアクターを追加する
        /// </summary>
        /// <param name="actor">追加するアクター</param>
        /// <returns>追加に成功したかどうか</returns>
        bool PhysicsManager::AddActor(physx::PxActor& actor)
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            if (!m_pScene)
            {
                return false;
            }

            if (actor.getScene() == m_pScene)
            {
                return true;
            }

            // 別のシーンに所属している
            if (actor.getScene())
            {
                return false;
            }

            m_pScene->addActor(actor);
            return actor.getScene() == m_pScene;
        }

        /// <summary>
        /// 物理シーンからアクターを削除する
        /// </summary>
        /// <param name="actor">削除するアクター</param>
        /// <returns>削除に成功したかどうか</returns>
        bool PhysicsManager::RemoveActor(physx::PxActor& actor)
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            if (!m_pScene || actor.getScene() != m_pScene)
            {
                return false;
            }

            m_pScene->removeActor(actor);
            return true;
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
        std::optional<RaycastHit> PhysicsManager::Raycast(const DirectX::SimpleMath::Vector3& origin,
                                                          const DirectX::SimpleMath::Vector3& direction,
                                                          float maxDistance,
                                                          PhysicsActorHandle ignoredActor) const
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            my::observer_ptr<const physx::PxRigidActor> ignoredPxActor = ignoredActor.m_pActor;

            if (!m_pScene || !std::isfinite(maxDistance) || maxDistance <= 0.0f)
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
            SceneQueryFilter queryFilter(ignoredPxActor);
            physx::PxQueryFilterData filterData;
            filterData.flags |= physx::PxQueryFlag::ePREFILTER;

            const physx::PxHitFlags hitFlags = physx::PxHitFlag::ePOSITION | physx::PxHitFlag::eNORMAL;

            if (!m_pScene->raycast(rayOrigin, unitDirection, maxDistance, hitBuffer, hitFlags, filterData, &queryFilter)
                || !hitBuffer.hasBlock)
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
}  // namespace System
