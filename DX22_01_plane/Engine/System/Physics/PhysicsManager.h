#pragma once

#include <PxPhysicsAPI.h>
#include <SimpleMath.h>
#include <mutex>
#include <my/observer_ptr.h>
#include <optional>
#include <unordered_set>

#include "IPhysicsResultReceiver.h"
#include "PhysicsActorHandle.h"
#include "PhysicsEventCallback.h"
#include "PxUniquePtr.h"
#include "engine/common/Singleton.h"

namespace System
{
    namespace Physics
    {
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
            std::unordered_set<my::observer_ptr<IPhysicsResultReceiver>> m_resultReceivers;

            mutable std::recursive_mutex m_mtx;

        private:
            PhysicsManager()  = default;
            ~PhysicsManager() = default;
        };
    }  // namespace Physics
}  // namespace System
