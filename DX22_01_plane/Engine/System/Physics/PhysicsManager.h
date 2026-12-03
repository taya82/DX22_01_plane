#pragma once

#include <PxPhysicsAPI.h>
#include <SimpleMath.h>
#include <memory>
#include <my/observer_ptr.h>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>

#include "Engine/Common/Singleton.h"
#include "IPhysicsResultReceiver.h"
#include "PhysicsActorHandle.h"
#include "PhysicsEventCallback.h"
#include "PxUniquePtr.h"

namespace Utility
{
    struct TriangleMeshData;
}

namespace System
{
    namespace Physics
    {
        class CollisionMesh;

        /// <summary>
        /// コリジョンメッシュの読み込みオプション
        /// </summary>
        struct CollisionMeshLoadOptions
        {
            bool flip       = false;
            float unitScale = 1.0f;
        };

        /// <summary>
        /// Sweepのヒット情報を格納する構造体
        /// </summary>
        struct SweepHit
        {
            PhysicsActorHandle actor;
            DirectX::SimpleMath::Vector3 position = DirectX::SimpleMath::Vector3::Zero;
            DirectX::SimpleMath::Vector3 normal   = DirectX::SimpleMath::Vector3::Up;
            float distance                        = 0.0f;
            DirectX::SimpleMath::Vector3 velocity = DirectX::SimpleMath::Vector3::Zero;
        };

        /// <summary>
        /// 当たり判定を統括するクラス
        /// </summary>
        class PhysicsManager : public Common::Singleton<PhysicsManager>
        {
            friend class Common::Singleton<PhysicsManager>;

        public:
            // GPUを使用するかを指定する。利用できない場合はCPUシーンへ切り替える。
            void OnAwake(bool useGPU = true);
            void OnDispose();

            void Step();

            // アクターの追加と削除
            [[nodiscard]] bool AddActor(physx::PxActor& actor);
            [[nodiscard]] bool RemoveActor(physx::PxActor& actor);

            void RegisterResultReceiver(my::observer_ptr<IPhysicsResultReceiver> receiver);
            void UnregisterResultReceiver(my::observer_ptr<IPhysicsResultReceiver> receiver);

            // 支持面を探す形状Sweep。自分自身・トリガー・判定専用形状を除外する。
            [[nodiscard]] std::optional<SweepHit> Sweep(const physx::PxGeometry& geometry,
                                                        const physx::PxTransform& pose,
                                                        const DirectX::SimpleMath::Vector3& direction,
                                                        float maxDistance,
                                                        PhysicsActorHandle ignoredActor = {}) const;

            // Loadは同じファイル・設定の生存中メッシュを共有する。
            [[nodiscard]] std::shared_ptr<const CollisionMesh> LoadCollisionMesh(const std::string& filename,
                                                                                 const CollisionMeshLoadOptions& options = {});

            // ゲーム単位の三角形から生成する。返されたメッシュは呼び出し元で共有する。
            [[nodiscard]] std::shared_ptr<const CollisionMesh> CreateCollisionMesh(const Utility::TriangleMeshData& data);

        public:
            // --- ゲッター ---

            [[nodiscard]] my::observer_ptr<physx::PxPhysics> GetPhysics() const
            {
                return m_pPhysics.get();
            }

        private:
            physx::PxDefaultAllocator m_allocator;
            physx::PxDefaultErrorCallback m_errorCallback;
            PxUniquePtr<physx::PxFoundation> m_pFoundation;
            PxUniquePtr<physx::PxPhysics> m_pPhysics;
            PxUniquePtr<physx::PxDefaultCpuDispatcher> m_pDispatcher;
            PxUniquePtr<physx::PxScene> m_pScene;
            PxUniquePtr<physx::PxCudaContextManager> m_pCudaContextManager;
            PhysicsEventCallback m_eventCallback;
            // 所有権は利用側に置き、キャッシュ自体はメッシュの寿命を延ばさない。
            std::unordered_map<std::string, std::weak_ptr<const CollisionMesh>> m_collisionMeshes;
            std::unordered_set<my::observer_ptr<IPhysicsResultReceiver>> m_resultReceivers;

        private:
            PhysicsManager()  = default;
            ~PhysicsManager() = default;
        };
    }  // namespace Physics
}  // namespace System
