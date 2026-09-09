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
        /// 形状を移動して調べた接触結果。distanceは形状の中心の移動距離。
        /// </summary>
        struct SweepHit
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

            // minNormalDotは法線と移動方向の逆向きの内積の下限。-1で法線による除外を無効にする。
            [[nodiscard]] std::optional<SweepHit> Sweep(const physx::PxGeometry& geometry,
                                                        const physx::PxTransform& pose,
                                                        const DirectX::SimpleMath::Vector3& direction,
                                                        float maxDistance,
                                                        PhysicsActorHandle ignoredActor = {},
                                                        float minNormalDot              = -1.0f) const;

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
