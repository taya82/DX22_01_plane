//インクルード=================================================
#include "PhysicsManager.h"

#include <cmath>
#include <vector>

// API
#include "engine/api/TimerAPI.h"

namespace System
{
    namespace Physics
    {
        namespace
        {
            /// <summary>
            /// レイキャストとスイープに共通のフィルター
            /// </summary>
            class SceneQueryFilter : public physx::PxQueryFilterCallback
            {
            private:
                my::observer_ptr<const physx::PxRigidActor> m_ignoredActor;
                physx::PxVec3 m_supportDirection;
                float m_minNormalDot;

            public:
                explicit SceneQueryFilter(my::observer_ptr<const physx::PxRigidActor> ignoredActor,
                                          const physx::PxVec3& supportDirection = physx::PxVec3(0.0f),
                                          float minNormalDot                    = -1.0f) :
                    m_ignoredActor(ignoredActor),
                    m_supportDirection(supportDirection),
                    m_minNormalDot(minNormalDot)
                {}

                /// <summary>
                /// 無視対象のアクターとトリガー形状を、衝突判定の対象から除外します。
                /// </summary>
                /// <param name="shape">判定対象の形状。</param>
                /// <param name="actor">判定対象のアクター。</param>
                /// <returns>除外する場合は eNONE、それ以外は eBLOCK。</returns>
                physx::PxQueryHitType::Enum preFilter(const physx::PxFilterData&,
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

                /// <summary>
                /// 衝突面の法線と支持方向の内積が下限値を下回るヒットを除外します。
                /// 下限値が -1 以下の場合は、法線による除外を行いません。
                /// </summary>
                /// <param name="hit">法線による判定を行うヒット情報。</param>
                /// <returns>除外する場合は eNONE、それ以外は eBLOCK。</returns>
                physx::PxQueryHitType::Enum postFilter(const physx::PxFilterData&,
                                                       const physx::PxQueryHit& hit,
                                                       const physx::PxShape*,
                                                       const physx::PxRigidActor*) override
                {
                    if (m_minNormalDot > -1.0f
                        && static_cast<const physx::PxLocationHit&>(hit).normal.dot(m_supportDirection)
                               < m_minNormalDot)
                    {
                        return physx::PxQueryHitType::eNONE;
                    }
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
        /// 指定した姿勢で動的剛体を生成する
        /// </summary>
        /// <param name="pose">生成時のワールド姿勢</param>
        /// <returns>生成した動的剛体。生成できなかった場合はnullptr</returns>
        physx::PxRigidDynamic* PhysicsManager::CreateRigidDynamic(const physx::PxTransform& pose)
        {
            return m_physics ? m_physics->createRigidDynamic(pose) : nullptr;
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
            return m_physics ? m_physics->createMaterial(staticFriction, dynamicFriction, restitution) : nullptr;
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
            return m_physics ? m_physics->createShape(geometry, material, isExclusive) : nullptr;
        }

        /// <summary>
        /// 物理シーンにアクターを追加する
        /// </summary>
        /// <param name="actor">追加するアクター</param>
        /// <returns>追加に成功したかどうか</returns>
        bool PhysicsManager::AddActor(physx::PxActor& actor)
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            if (!m_scene)
            {
                return false;
            }

            if (actor.getScene() == m_scene)
            {
                return true;
            }

            // 別のシーンに所属している
            if (actor.getScene())
            {
                return false;
            }

            m_scene->addActor(actor);
            return true;
        }

        /// <summary>
        /// 物理シーンからアクターを削除する
        /// </summary>
        /// <param name="actor">削除するアクター</param>
        /// <returns>削除に成功したかどうか</returns>
        bool PhysicsManager::RemoveActor(physx::PxActor& actor)
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            if (!m_scene || actor.getScene() != m_scene)
            {
                return false;
            }

            m_scene->removeActor(actor);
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
            SceneQueryFilter queryFilter(ignoredPxActor);
            physx::PxQueryFilterData filterData;
            filterData.flags |= physx::PxQueryFlag::ePREFILTER;

            const physx::PxHitFlags hitFlags = physx::PxHitFlag::ePOSITION | physx::PxHitFlag::eNORMAL;

            if (!m_scene->raycast(rayOrigin, unitDirection, maxDistance, hitBuffer, hitFlags, filterData, &queryFilter)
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

        /// <summary>
        /// シーン内へジオメトリをスイープし、最も近い接触結果を取得する
        /// </summary>
        /// <param name="geometry">スイープするジオメトリ</param>
        /// <param name="pose">ジオメトリの初期位置と回転</param>
        /// <param name="direction">スイープの方向（正規化されている必要があります）</param>
        /// <param name="maxDistance">スイープの最大距離</param>
        /// <param name="ignoredActor">無視するアクター</param>
        /// <param name="minNormalDot">法線の最小内積</param>
        /// <returns>最も近い接触結果、接触がなければstd::nullopt</returns>
        std::optional<SweepHit> PhysicsManager::Sweep(const physx::PxGeometry& geometry,
                                                      const physx::PxTransform& pose,
                                                      const DirectX::SimpleMath::Vector3& direction,
                                                      float maxDistance,
                                                      PhysicsActorHandle ignoredActor,
                                                      float minNormalDot) const
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);
            physx::PxVec3 unitDirection(direction.x, direction.y, direction.z);
            if (!m_scene || !pose.isValid() || !std::isfinite(maxDistance) || maxDistance < 0.0f
                || !unitDirection.isFinite() || unitDirection.magnitudeSquared() <= 0.000001f)
            {
                return std::nullopt;
            }
            unitDirection.normalize();

            physx::PxSweepBuffer hitBuffer;
            SceneQueryFilter queryFilter(ignoredActor.m_pActor, -unitDirection, minNormalDot);
            physx::PxQueryFilterData filterData;
            filterData.flags |= physx::PxQueryFlag::ePREFILTER | physx::PxQueryFlag::ePOSTFILTER;
            // 初期重なりでも実際の分離法線を取得し、壁への重なりを路面と誤認しない。
            const physx::PxHitFlags hitFlags =
                physx::PxHitFlag::ePOSITION | physx::PxHitFlag::eNORMAL | physx::PxHitFlag::eMTD;
            if (!m_scene
                     ->sweep(geometry, pose, unitDirection, maxDistance, hitBuffer, hitFlags, filterData, &queryFilter)
                || !hitBuffer.hasBlock)
            {
                return std::nullopt;
            }

            const auto& hit = hitBuffer.block;
            // 開始時に重なっていた場合、PhysXの接触位置は未定義なので中心を返す。
            const auto position = hit.hadInitialOverlap() ? pose.p : hit.position;
            SweepHit result;
            result.position = {position.x, position.y, position.z};
            result.normal   = {hit.normal.x, hit.normal.y, hit.normal.z};
            result.distance = hit.hadInitialOverlap() ? 0.0f : hit.distance;
            return result;
        }
    }  // namespace Physics
}  // namespace System
