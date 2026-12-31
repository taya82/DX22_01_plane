#pragma once

#include <SimpleMath.h>
#include <functional>
#include <my/observer_ptr.h>

#include "Component.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/System/Physics/IPhysicsEventReceiver.h"
#include "Engine/System/Physics/PxUniquePtr.h"

#ifdef _DEBUG
    #include <foundation/PxTransform.h>
#endif

namespace physx
{
    class PxGeometryHolder;
    class PxShape;
    class PxMaterial;
}  // namespace physx

namespace Game
{
    namespace Component
    {
        class Transform;
        class Rigidbody;

        /// <summary>
        /// 当たり判定を表現する基底クラス
        /// </summary>
        class Collider : public Component, public System::Physics::IPhysicsEventReceiver
        {
            TYPE_INFO(Collider, &Component::s_typeInfo);

        public:
            // コライダーの種類
            enum class Type
            {
                Sphere,
                Box,
                Wheel,
                Mesh,
                CarBody,
            };

        public:
            explicit Collider(Game::Object::GameObject& owner, Type type, bool queryOnly = false);

            // 衝突・トリガー時のコールバック
            std::function<void(my::observer_ptr<Collider>)> onCollisionEnter;
            std::function<void(my::observer_ptr<Collider>)> onTriggerEnter;

            /// <summary>
            /// トリガーモードかどうかを返す
            /// </summary>
            /// <returns>トリガーモードであればtrue、そうでなければfalse</returns>
            [[nodiscard]] bool IsTrigger() const
            {
                return m_isTrigger;
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetType() const -> Type;

            [[nodiscard]] auto GetStaticfriction() const -> float;

            [[nodiscard]] auto GetDynamicfriction() const -> float;

            [[nodiscard]] auto GetRestitution() const -> float;

            [[nodiscard]] auto GetCenterOffset() const -> DirectX::SimpleMath::Vector3;

            // --- セッター ---

            void SetStaticFriction(float friction);

            void SetDynamicFriction(float friction);

            void SetRestitution(float restitution);

            void SetTrigger(bool isTrigger);

            void SetCenterOffset(const DirectX::SimpleMath::Vector3& offset);

        protected:
            Type m_type;
            const bool m_queryOnly;  // 通常接触・トリガーを使わず、シーンクエリだけに参加する

            my::observer_ptr<Transform> m_pTransform;
            my::observer_ptr<Rigidbody> m_pRigidbody;

            System::Physics::PxUniquePtr<physx::PxShape> m_pShape;
            System::Physics::PxUniquePtr<physx::PxMaterial> m_pMaterial;

            bool m_isTrigger;
            DirectX::SimpleMath::Vector3 m_centerOffset {0.0f, 0.0f, 0.0f};

        protected:
            void OnAwake() override;
            void OnDestroy() override;
            void OnEnable() override;
            void OnDisable() override;

            [[nodiscard]] bool AttachShape(physx::PxShape& shape);
            void DetachShape();

            [[nodiscard]] static bool TryUpdateDimension(float& current, float value);
            [[nodiscard]] static bool TryUpdateDimension(DirectX::SimpleMath::Vector3& current, const DirectX::SimpleMath::Vector3& value);

#ifdef _DEBUG
            // デバッグ表示に対応する形状だけがオーバーライドする。
            virtual void DrawDebugShape(const physx::PxGeometryHolder&, const physx::PxTransform&) const {}
            void SetDebugDrawState(const DirectX::SimpleMath::Vector3& scale, const physx::PxTransform& pose) const;
#endif

        private:
            // 物理側から通知を受け取る
            void OnCollisionEnter(System::Physics::IPhysicsEventReceiver& other) override;
            void OnTriggerEnter(System::Physics::IPhysicsEventReceiver& other) override;

            virtual void CalulateShapeGeometry() = 0;

#ifdef _DEBUG
            // 生存中のColliderを一括表示するデバッグ機能
            void RegisterDebugDraw();
            void UnregisterDebugDraw();
            void DebugDraw() const;
            static void DebugDrawMenu();
            static void DebugDrawAll(const System::Scene::Scene& scene);
#endif
        };
    }  // namespace Component
}  // namespace Game
