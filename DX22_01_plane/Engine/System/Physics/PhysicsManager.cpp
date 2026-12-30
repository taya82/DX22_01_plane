//インクルード=================================================
#include "PhysicsManager.h"
#include "Engine/System/Debug/Profiler.h"

#include <PxPhysicsAPI.h>
#include <bit>
#include <cmath>
#include <cooking/PxCooking.h>
#include <filesystem>
#include <limits>
#include <utility>
#include <vector>

#include "CollisionMesh.h"
#include "Engine/System/Debug/Logger.h"
#include "Engine/Utility/TriangleMeshData.h"
#include "PhysXMathConversion.h"

// API
#include "Engine/API/TimerAPI.h"

namespace System
{
    namespace Physics
    {
        namespace
        {
            /// <summary>
            /// ファイルのパス、座標系、単位倍率から衝突メッシュのキーを生成する
            /// </summary>
            std::string MakeCollisionMeshKey(const std::string& filename, const CollisionMeshLoadOptions& options)
            {
                if (filename.empty() || !std::isfinite(options.unitScale) || options.unitScale <= 0.0f)
                {
                    Debug::Logger::Error("Invalid collision mesh path or options: ", filename);
                    return {};
                }

                // 取得時にファイルの存在確認が発生しないよう、パスは文字列上で正規化する。
                std::error_code error;
                const auto path = std::filesystem::absolute(filename, error).lexically_normal();
                if (error)
                {
                    Debug::Logger::Error("Invalid collision mesh path: ", filename);
                    return {};
                }

                // 倍率はfloatのビット表現を使い、小数文字列の丸めによるキーの衝突を避ける。
                return path.generic_string() + (options.flip ? "@flip@" : "@no_flip@") + std::to_string(std::bit_cast<uint32_t>(options.unitScale));
            }

            /// <summary>
            /// シーンクエリフィルター
            /// </summary>
            class SceneQueryFilter : public physx::PxQueryFilterCallback
            {
            public:
                /// <summary>
                /// メンバ変数の初期化
                /// </summary>
                explicit SceneQueryFilter(my::observer_ptr<const physx::PxRigidActor> actor, physx::PxVec3 supportUp = physx::PxVec3(0)) :
                    m_pIgnoredActor(actor),
                    m_supportUp(supportUp)
                {}

                /// <summary>
                /// フィルターの前処理
                /// </summary>
                physx::PxQueryHitType::Enum preFilter(const physx::PxFilterData&,
                                                      const physx::PxShape* shape,
                                                      const physx::PxRigidActor* actor,
                                                      physx::PxHitFlags&) override
                {
                    return actor == m_pIgnoredActor || (shape && (shape->getFlags() & physx::PxShapeFlag::eTRIGGER_SHAPE))
                                   || (m_supportUp.magnitudeSquared() > 0.0f && shape && !(shape->getFlags() & physx::PxShapeFlag::eSIMULATION_SHAPE))
                               ? physx::PxQueryHitType::eNONE
                               : physx::PxQueryHitType::eBLOCK;
                }

                /// <summary>
                /// フィルターの後処理
                /// </summary>
                physx::PxQueryHitType::Enum postFilter(const physx::PxFilterData&,
                                                       const physx::PxQueryHit& hit,
                                                       const physx::PxShape*,
                                                       const physx::PxRigidActor*) override
                {
                    if (m_supportUp.magnitudeSquared() > 0.0f)
                    {
                        const auto& locationHit = static_cast<const physx::PxLocationHit&>(hit);
                        if (locationHit.normal.dot(m_supportUp) <= 0.1f)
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
            m_pPhysics.reset(PxCreatePhysics(PX_PHYSICS_VERSION, *m_pFoundation, m_tolerancesScale, true));
            if (!m_pPhysics)
            {
                OnDispose();
                return;
            }

            // GPUを利用する場合はCUDAコンテキストマネージャを作成する
            if (useGPU)
            {
                const physx::PxCudaContextManagerDesc cudaDesc;
                m_pCudaContextManager.reset(PxCreateCudaContextManager(*m_pFoundation, cudaDesc, PxGetProfilerCallback()));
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
            // シーンのロードタスクは回収済み。PhysXより先にバッファとメッシュを解放する。
            m_preloadedAssets.Dispose();
            {
                std::lock_guard lock(m_collisionMeshMtx);
                m_pendingMeshes.clear();
                m_collisionMeshes.clear();
            }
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
            if (m_pScene)
            {
                // シミュレーションを進める
                m_pScene->simulate(Utility::Timer::FIXED_DELTA_TIME);

                // 計算が完了するのを待つ
#if defined(ENABLE_PROFILER)
                const auto fetchStart = std::chrono::steady_clock::now();
#endif
                m_pScene->fetchResults(true);
#if defined(ENABLE_PROFILER)
                // Physics に含まれる結果取得時間。メインスレッドの合計には再加算しない。
                const std::chrono::duration<double, std::milli> fetchTime = std::chrono::steady_clock::now() - fetchStart;
                auto& counters = Debug::Profiler::Counts();
                counters.fetchMs += fetchTime.count();
                counters.gpuDynamics = m_pCudaContextManager != nullptr;
#endif

                const std::vector<IPhysicsResultReceiver*> receivers(m_resultReceivers.begin(), m_resultReceivers.end());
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

            m_resultReceivers.erase(receiver);
        }

        /// <summary>
        /// 形状を指定方向へ移動させ、最も近い支持面の位置・法線・接触点の速度を取得する
        /// </summary>
        /// <param name="geometry">判定に使用する形状</param>
        /// <param name="pose">判定開始時の形状の位置と回転（ワールド座標）</param>
        /// <param name="direction">形状を移動させる方向（ワールド座標）。関数内で正規化する</param>
        /// <param name="maxDistance">形状を移動させる最大距離。0以上の有限値を指定する</param>
        /// <param name="ignoredActor">判定から除外するアクター。自身への接触を避けるために指定する</param>
        /// <returns>支持面のヒット情報。入力が不正、支持面がない、または接触位置・法線が不正な場合はstd::nullopt</returns>
        std::optional<SweepHit> PhysicsManager::Sweep(const physx::PxGeometry& geometry,
                                                      const physx::PxTransform& pose,
                                                      const DirectX::SimpleMath::Vector3& direction,
                                                      float maxDistance,
                                                      PhysicsActorHandle ignoredActor) const
        {
            // シーンと入力値を確認する。長さがほぼ0の方向は正規化できないため除外する。
            auto unitDirection = ToPxVec3(direction);
            if (!m_pScene || !pose.isValid() || !unitDirection.isFinite() || unitDirection.magnitudeSquared() < 0.000001f
                || !std::isfinite(maxDistance) || maxDistance < 0.0f)
            {
                return std::nullopt;
            }

            // PhysXへ渡す方向を単位ベクトルにし、移動距離はmaxDistanceで指定する。
            unitDirection.normalize();

            // 事前フィルターで自身・トリガー・シミュレーションに使わない形状を除外する。
            // 事後フィルターでは、移動方向の逆側を向く法線を持つ面だけを支持面として残す。
            // 下向きのSweepなら、壁や下面ではなく上向きの面を探すことになる。
            SceneQueryFilter filter(ignoredActor.GetActor(), -unitDirection);
            physx::PxQueryFilterData queryData;
            queryData.flags |= physx::PxQueryFlag::ePREFILTER | physx::PxQueryFlag::ePOSTFILTER;

            // 接触位置・法線に加え、開始時に形状が重なっていた場合の押し出し情報も要求する。
            const auto hitFlags = physx::PxHitFlag::ePOSITION | physx::PxHitFlag::eNORMAL | physx::PxHitFlag::eMTD;
            physx::PxSweepBuffer buffer;

            // フィルターを通過した最も近いヒットを取得する。支持面がなければ結果を返さない。
            PROFILE_COUNT(sweeps++);
            if (!m_pScene->sweep(geometry, pose, unitDirection, maxDistance, buffer, hitFlags, queryData, &filter) || !buffer.hasBlock)
            {
                return std::nullopt;
            }

            // 不正な接触情報を、接地処理などの呼び出し元へ渡さない。
            const auto& hit = buffer.block;
            if (!hit.position.isFinite() || !hit.normal.isFinite())
            {
                return std::nullopt;
            }
            // PhysXの型をエンジン側のヒット情報に変換する。
            SweepHit result;
            result.position = ToVector3(hit.position);
            result.normal   = ToVector3(hit.normal);
            result.distance = hit.distance;
            result.actor    = PhysicsActorHandle(hit.actor);

            // 動く支持面では、並進だけでなく回転による接触点の速度も取得する。
            // 静的アクターの場合はSweepHitの初期値（速度0）のままにする。
            if (const auto body = hit.actor->is<physx::PxRigidBody>())
            {
                result.velocity = ToVector3(physx::PxRigidBodyExt::getVelocityAtPos(*body, hit.position));
            }

            return result;
        }

        /// <summary>
        /// 衝突メッシュを事前に読み込み、Cooking済みのデータを一時保持する
        /// </summary>
        /// <param name="filename">読み込むファイルのパス</param>
        /// <param name="options">メッシュの読み込みオプション</param>
        /// <returns>読み込みに成功したかどうか</returns>
        bool PhysicsManager::PreloadCollisionMesh(const std::string& filename, const CollisionMeshLoadOptions& options)
        {
            const auto key = MakeCollisionMeshKey(filename, options);
            if (!m_pPhysics || key.empty())
            {
                return false;
            }

            // 旧シーンの終了後も、新シーンでSetMeshするまでメッシュを保持する。
            if (auto cached = FindCollisionMesh(key))
            {
                return m_preloadedAssets.Load(
                    [&]()
                    {
                        return cached;
                    });
            }

            {
                std::lock_guard lock(m_collisionMeshMtx);
                if (m_pendingMeshes.contains(key))
                {
                    return true;
                }
            }

            // ファイルの読み込みとCooking中はキャッシュをロックしない。
            Utility::TriangleMeshData data;
            auto cooked = std::make_unique<physx::PxDefaultMemoryOutputStream>();
            if (!Utility::LoadTriangleMeshData(filename, options.flip, options.unitScale, data) || !CookCollisionMesh(data, *cooked))
            {
                return false;
            }

            std::lock_guard lock(m_collisionMeshMtx);
            m_pendingMeshes.try_emplace(key, std::move(cooked));
            return true;
        }

        /// <summary>
        /// シーン初期化後、またはロード失敗・キャンセル後に一時保持を解除する
        /// </summary>
        void PhysicsManager::ReleasePreloadedAssets()
        {
            m_preloadedAssets.Clear();

            std::lock_guard lock(m_collisionMeshMtx);
            m_pendingMeshes.clear();
        }

        /// <summary>
        /// 事前ロードした衝突メッシュを取得し、初回のみゲームスレッドでPhysXに登録する
        /// </summary>
        /// <param name="filename">事前ロードしたファイルのパス</param>
        /// <param name="options">事前ロード時の読み込みオプション</param>
        /// <returns>未ロードまたは登録に失敗した場合は空のshared_ptrを返す</returns>
        std::shared_ptr<const CollisionMesh> PhysicsManager::GetLoadedCollisionMesh(const std::string& filename,
                                                                                    const CollisionMeshLoadOptions& options)
        {
            const auto key = MakeCollisionMeshKey(filename, options);
            if (!m_pPhysics || key.empty())
            {
                return {};
            }

            if (auto cached = FindCollisionMesh(key))
            {
                return cached;
            }

            // 要求されたメッシュだけを取り出し、ロックを解除してからPhysXに登録する。
            std::unique_ptr<physx::PxDefaultMemoryOutputStream> cooked;
            {
                std::lock_guard lock(m_collisionMeshMtx);
                const auto it = m_pendingMeshes.find(key);
                if (it == m_pendingMeshes.end())
                {
                    return {};
                }

                cooked = std::move(it->second);
                m_pendingMeshes.erase(it);
            }

            std::shared_ptr<const CollisionMesh> mesh;
            const bool loaded = m_preloadedAssets.Load(
                [&]()
                {
                    mesh = RegisterCollisionMesh(*cooked, key);
                    return mesh;
                });
            return loaded ? mesh : nullptr;
        }

        /// <summary>
        /// キーに対応する生存中の衝突メッシュを取得する内部関数
        /// </summary>
        std::shared_ptr<const CollisionMesh> PhysicsManager::FindCollisionMesh(const std::string& key) const
        {
            std::lock_guard lock(m_collisionMeshMtx);
            const auto it = m_collisionMeshes.find(key);
            return it != m_collisionMeshes.end() ? it->second.lock() : nullptr;
        }

        /// <summary>
        /// ファイルから衝突メッシュを同期読み込みする
        /// </summary>
        std::shared_ptr<const CollisionMesh> PhysicsManager::LoadCollisionMesh(const std::string& filename, const CollisionMeshLoadOptions& options)
        {
            const auto key = MakeCollisionMeshKey(filename, options);
            if (!m_pPhysics || key.empty())
            {
                return {};
            }

            if (auto cached = FindCollisionMesh(key))
            {
                return cached;
            }

            Utility::TriangleMeshData data;
            physx::PxDefaultMemoryOutputStream cooked;
            if (!Utility::LoadTriangleMeshData(filename, options.flip, options.unitScale, data) || !CookCollisionMesh(data, cooked))
            {
                return {};
            }

            return RegisterCollisionMesh(cooked, key);
        }

        /// <summary>
        /// ゲーム単位の三角形データから衝突メッシュを生成する
        /// </summary>
        std::shared_ptr<const CollisionMesh> PhysicsManager::CreateCollisionMesh(const Utility::TriangleMeshData& data)
        {
            if (!m_pPhysics)
            {
                return {};
            }

            physx::PxDefaultMemoryOutputStream cooked;
            if (!CookCollisionMesh(data, cooked))
            {
                return {};
            }

            return RegisterCollisionMesh(cooked);
        }

        /// <summary>
        /// 三角形データを検証し、PhysXに登録せずにCookingする内部関数
        /// </summary>
        bool PhysicsManager::CookCollisionMesh(const Utility::TriangleMeshData& data, physx::PxOutputStream& output) const
        {
            // 手続き生成から渡されたデータにも、ファイル読み込みと同じ検証を行う。
            constexpr auto MAX_COUNT = (std::numeric_limits<physx::PxU32>::max)();
            if (data.positions.empty() || data.indices.empty() || data.indices.size() % 3 != 0 || data.positions.size() > MAX_COUNT
                || data.indices.size() > MAX_COUNT)
            {
                Debug::Logger::Error("CookCollisionMesh: invalid vertex or index count");
                return false;
            }

            std::vector<physx::PxVec3> vertices;
            vertices.reserve(data.positions.size());
            for (const auto& p : data.positions)
            {
                if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z))
                {
                    Debug::Logger::Error("CookCollisionMesh: non-finite vertex");
                    return false;
                }
                vertices.emplace_back(p.x, p.y, p.z);
            }

            for (const auto index : data.indices)
            {
                if (index >= vertices.size())
                {
                    Debug::Logger::Error("CookCollisionMesh: index out of range");
                    return false;
                }
            }

            // データはすでにゲーム単位。ここで倍率やノード変換を追加しない。
            physx::PxTriangleMeshDesc desc;
            desc.points.count     = static_cast<physx::PxU32>(vertices.size());
            desc.points.stride    = sizeof(physx::PxVec3);
            desc.points.data      = vertices.data();
            desc.triangles.count  = static_cast<physx::PxU32>(data.indices.size() / 3);
            desc.triangles.stride = 3 * sizeof(uint32_t);
            desc.triangles.data   = data.indices.data();

            physx::PxCookingParams params(m_tolerancesScale);
            params.buildGPUData = true;
            if (!PxCookTriangleMesh(params, desc, output))
            {
                Debug::Logger::Error("CookCollisionMesh: cooking failed");
                return false;
            }

            return true;
        }

        /// <summary>
        /// Cooking済みのデータをPhysXに登録する。ファイルから読み込んだ場合はキャッシュに追加する。
        /// </summary>
        std::shared_ptr<const CollisionMesh> PhysicsManager::RegisterCollisionMesh(const physx::PxDefaultMemoryOutputStream& cooked,
                                                                                   const std::string& key)
        {
            physx::PxDefaultMemoryInputData input(cooked.getData(), cooked.getSize());
            PxUniquePtr<physx::PxTriangleMesh> nativeMesh(m_pPhysics->createTriangleMesh(input));
            if (!nativeMesh)
            {
                Debug::Logger::Error("Failed to register collision mesh: ", key);
                return {};
            }

            auto mesh = std::make_shared<const CollisionMesh>(CollisionMesh::PassKey(), std::move(nativeMesh));
            if (!key.empty())
            {
                std::lock_guard lock(m_collisionMeshMtx);
                std::erase_if(m_collisionMeshes,
                              [](const auto& entry)
                              {
                                  return entry.second.expired();
                              });
                m_collisionMeshes[key] = mesh;
            }
            return mesh;
        }
    }  // namespace Physics
}  // namespace System
