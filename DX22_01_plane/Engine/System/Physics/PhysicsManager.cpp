//インクルード=================================================
#include "PhysicsManager.h"

#include <PxPhysicsAPI.h>
#include <cmath>
#include <vector>

#include "PhysXMathConversion.h"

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
                explicit SceneQueryFilter(my::observer_ptr<const physx::PxRigidActor> actor,
                                          physx::PxVec3 supportUp = physx::PxVec3(0)) :
                    m_pIgnoredActor(actor),
                    m_supportUp(supportUp)
                {}

                physx::PxQueryHitType::Enum preFilter(const physx::PxFilterData&,
                                                      const physx::PxShape* shape,
                                                      const physx::PxRigidActor* actor,
                                                      physx::PxHitFlags&) override
                {
                    return actor == m_pIgnoredActor
                                   || (shape && (shape->getFlags() & physx::PxShapeFlag::eTRIGGER_SHAPE))
                                   || (m_supportUp.magnitudeSquared() > 0.0f && shape
                                       && !(shape->getFlags() & physx::PxShapeFlag::eSIMULATION_SHAPE))
                               ? physx::PxQueryHitType::eNONE
                               : physx::PxQueryHitType::eBLOCK;
                }

                physx::PxQueryHitType::Enum postFilter(const physx::PxFilterData&,
                                                       const physx::PxQueryHit& hit,
                                                       const physx::PxShape*,
                                                       const physx::PxRigidActor*) override
                {
                    if (m_supportUp.magnitudeSquared() > 0.0f)
                    {
                        const auto& sweepHit = static_cast<const physx::PxSweepHit&>(hit);
                        if (sweepHit.normal.dot(m_supportUp) <= 0.1f)
                        {
                            return physx::PxQueryHitType::eNONE;
                        }
                    }
                    return physx::PxQueryHitType::eBLOCK;
                }

            private:
                const my::observer_ptr<const physx::PxRigidActor> m_pIgnoredActor;
                const physx::PxVec3 m_supportUp;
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
        /// PhysXの初期化処理
        /// </summary>
        void PhysicsManager::OnAwake(bool useGPU)
        {
            if (m_pFoundation)
            {
                return;
            }
            // --- PhysXの初期化 ---
            m_pFoundation.reset(PxCreateFoundation(PX_PHYSICS_VERSION, m_allocator, m_errorCallback));
            if (!m_pFoundation)
            {
                return;
            }

            // PVD(Visual Debugger)は一旦なしでPhysicsを構築
            m_pPhysics.reset(PxCreatePhysics(PX_PHYSICS_VERSION, *m_pFoundation, physx::PxTolerancesScale(), true));
            if (!m_pPhysics)
            {
                OnDispose();
                return;
            }

            // GPUを利用する場合はCUDAコンテキストマネージャを作成する
            if (useGPU)
            {
                const physx::PxCudaContextManagerDesc cudaDesc;
                m_pCudaContextManager.reset(
                    PxCreateCudaContextManager(*m_pFoundation, cudaDesc, PxGetProfilerCallback()));
                if (m_pCudaContextManager && !m_pCudaContextManager->contextIsValid())
                {
                    m_pCudaContextManager.reset();
                }
            }

            // シーン（物理空間）の設定
            physx::PxSceneDesc sceneDesc(m_pPhysics->getTolerancesScale());
            sceneDesc.gravity = physx::PxVec3(0.0f, -9.81f, 0.0f);        // 重力
            m_pDispatcher.reset(physx::PxDefaultCpuDispatcherCreate(1));  // 1スレッド
            sceneDesc.cpuDispatcher           = m_pDispatcher.get();
            sceneDesc.filterShader            = CollisionFilterShader;
            sceneDesc.simulationEventCallback = &m_eventCallback;

            // GPUを利用する場合はGPUシミュレーションを有効化する
            if (m_pCudaContextManager)
            {
                sceneDesc.cudaContextManager = m_pCudaContextManager.get();
                sceneDesc.flags |= physx::PxSceneFlag::eENABLE_GPU_DYNAMICS | physx::PxSceneFlag::eENABLE_PCM;
                sceneDesc.broadPhaseType = physx::PxBroadPhaseType::eGPU;
                sceneDesc.solverType     = physx::PxSolverType::eTGS;
            }

            // シーン作成
            m_pScene.reset(m_pPhysics->createScene(sceneDesc));
            if (!m_pScene && m_pCudaContextManager)
            {
                // GPUシーンを作れない環境でも従来の剛体シミュレーションは利用できる。
                sceneDesc.cudaContextManager = nullptr;
                sceneDesc.flags.clear(physx::PxSceneFlag::eENABLE_GPU_DYNAMICS);
                sceneDesc.broadPhaseType = physx::PxBroadPhaseType::eABP;
                sceneDesc.solverType     = physx::PxSolverType::ePGS;
                m_pCudaContextManager.reset();
                m_pScene.reset(m_pPhysics->createScene(sceneDesc));
            }
        }

        /// <summary>
        /// PhysXの解放処理
        /// </summary>
        void PhysicsManager::OnDispose()
        {
            m_resultReceivers.clear();

            // --- PhysXの解放（作成と逆順） ---
            m_pScene.reset();
            m_pDispatcher.reset();
            m_pPhysics.reset();
            m_pCudaContextManager.reset();
            m_pFoundation.reset();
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

            if (actor.getScene() == m_pScene.get())
            {
                return true;
            }

            // 別のシーンに所属している
            if (actor.getScene())
            {
                return false;
            }

            m_pScene->addActor(actor);
            return actor.getScene() == m_pScene.get();
        }

        /// <summary>
        /// 物理シーンからアクターを削除する
        /// </summary>
        /// <param name="actor">削除するアクター</param>
        /// <returns>削除に成功したかどうか</returns>
        bool PhysicsManager::RemoveActor(physx::PxActor& actor)
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            if (!m_pScene || actor.getScene() != m_pScene.get())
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
        void PhysicsManager::RegisterResultReceiver(my::observer_ptr<IPhysicsResultReceiver> receiver)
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
        void PhysicsManager::UnregisterResultReceiver(my::observer_ptr<IPhysicsResultReceiver> receiver)
        {
            if (!receiver)
            {
                return;
            }

            std::lock_guard<std::recursive_mutex> lock(m_mtx);
            m_resultReceivers.erase(receiver);
        }

        /// <summary>
        /// 支持面の位置・法線・移動速度を取得する。初期重なりにはMTDの接触情報を使う。
        /// </summary>
        /// <param name="geometry">スイープする形状</param>
        /// <param name="pose">形状の初期位置と回転</param>
        /// <param name="direction">スイープの方向</param>
        /// <param name="maxDistance">スイープの最大距離</param>
        /// <param name="ignoredActor">無視するアクター</param>
        /// <returns>スイープのヒット情報</returns>
        std::optional<SweepHit> PhysicsManager::Sweep(const physx::PxGeometry& geometry,
                                                      const physx::PxTransform& pose,
                                                      const DirectX::SimpleMath::Vector3& direction,
                                                      float maxDistance,
                                                      PhysicsActorHandle ignoredActor) const
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);
            auto unitDirection = ToPxVec3(direction);
            if (!m_pScene || !pose.isValid() || !unitDirection.isFinite()
                || unitDirection.magnitudeSquared() < 0.000001f || !std::isfinite(maxDistance) || maxDistance < 0.0f)
            {
                return std::nullopt;
            }
            unitDirection.normalize();

            SceneQueryFilter filter(ignoredActor.GetActor(), -unitDirection);
            physx::PxQueryFilterData data;
            data.flags |= physx::PxQueryFlag::ePREFILTER | physx::PxQueryFlag::ePOSTFILTER;
            physx::PxSweepBuffer buffer;
            const auto flags = physx::PxHitFlag::ePOSITION | physx::PxHitFlag::eNORMAL | physx::PxHitFlag::eMTD;
            if (!m_pScene->sweep(geometry, pose, unitDirection, maxDistance, buffer, flags, data, &filter)
                || !buffer.hasBlock)
            {
                return std::nullopt;
            }

            const auto& hit = buffer.block;
            if (!hit.position.isFinite() || !hit.normal.isFinite())
            {
                return std::nullopt;
            }
            SweepHit result;
            result.position = ToVector3(hit.position);
            result.normal   = ToVector3(hit.normal);
            result.distance = hit.distance;
            result.actor    = PhysicsActorHandle(hit.actor);
            if (const auto body = hit.actor->is<physx::PxRigidBody>())
            {
                result.velocity = ToVector3(physx::PxRigidBodyExt::getVelocityAtPos(*body, hit.position));
            }
            return result;
        }

    }  // namespace Physics
}  // namespace System
