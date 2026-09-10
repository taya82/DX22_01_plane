#pragma once

#include <PxPhysicsAPI.h>
#include <SimpleMath.h>
#include <mutex>
#include <optional>
#include <unordered_set>

#include "IPhysicsResultReceiver.h"
#include "PhysicsActorHandle.h"
#include "PhysicsEventCallback.h"
#include "engine/common/Singleton.h"

namespace System
{
    namespace Physics
    {
        /// <summary>
        /// レイキャストのヒット情報
        /// </summary>
        struct RaycastHit
        {
            DirectX::SimpleMath::Vector3 position = DirectX::SimpleMath::Vector3::Zero;
            DirectX::SimpleMath::Vector3 normal   = DirectX::SimpleMath::Vector3::Up;
            float distance                        = 0.0f;
        };

        /// <summary>
        /// 当たり判定を統括するクラス
        /// </summary>
        class PhysicsManager : public Common::Singleton<PhysicsManager>
        {
            friend class Common::Singleton<PhysicsManager>;

        public:
            void OnAwake();
            void OnDispose();

            void Step();

            [[nodiscard]] physx::PxRigidDynamic* CreateRigidDynamic(const physx::PxTransform& pose);

            // 返されたジョイントは所有側がActorより先にreleaseする。
            [[nodiscard]] physx::PxD6Joint* CreateD6Joint(PhysicsActorHandle actor0,
                                                         const physx::PxTransform& localPose0,
                                                         PhysicsActorHandle actor1,
                                                         const physx::PxTransform& localPose1);

            [[nodiscard]] physx::PxMaterial* CreateMaterial(float staticFriction,
                                                            float dynamicFriction,
                                                            float restitution);

            [[nodiscard]] physx::PxShape* CreateShape(const physx::PxGeometry& geometry,
                                                      physx::PxMaterial& material,
                                                      bool isExclusive = true);

            // アクターの追加と削除
            [[nodiscard]] bool AddActor(physx::PxActor& actor);
            [[nodiscard]] bool RemoveActor(physx::PxActor& actor);

            void RegisterResultReceiver(IPhysicsResultReceiver* receiver);
            void UnregisterResultReceiver(IPhysicsResultReceiver* receiver);

            // シーン内へレイを飛ばし、最も近い接触結果を取得する
            [[nodiscard]] std::optional<RaycastHit> Raycast(const DirectX::SimpleMath::Vector3& origin,
                                                            const DirectX::SimpleMath::Vector3& direction,
                                                            float maxDistance,
                                                            PhysicsActorHandle ignoredActor = {}) const;

        private:
            physx::PxDefaultAllocator m_allocator;
            physx::PxDefaultErrorCallback m_errorCallback;
            physx::PxFoundation* m_foundation;
            physx::PxPhysics* m_physics;
            physx::PxDefaultCpuDispatcher* m_dispatcher;
            physx::PxScene* m_scene;
            PhysicsEventCallback m_eventCallback;
            std::unordered_set<IPhysicsResultReceiver*> m_resultReceivers;

            mutable std::recursive_mutex m_mtx;

        private:
            PhysicsManager();
            ~PhysicsManager() = default;
        };
    }  // namespace Physics
}  // namespace System
