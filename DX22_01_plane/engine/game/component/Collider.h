#pragma once

#include <SimpleMath.h>
#include <functional>
#include <my/observer_ptr.h>
#include <optional>
#include <unordered_map>
#include <vector>

#include "Component.h"
#include "engine/common/TypeInfoMacro.h"
#include "engine/system/physics/IPhysicsEventReceiver.h"
#include "engine/system/physics/PxUniquePtr.h"

namespace physx
{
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
            };

        public:
            explicit Collider(Type type);

            // 衝突・トリガー時のコールバック
            std::function<void(my::observer_ptr<Collider>)> onCollisionEnter;
            std::function<void(my::observer_ptr<Collider>)> onTriggerEnter;

            void Initialize() override;
            void Finalize() override;

            // 条件を満たす接触点の中から、法線が指定した上方向に最も向いているものを探す
            [[nodiscard]] std::optional<System::Physics::ContactPoint> FindSupportContact(
                const DirectX::SimpleMath::Vector3& up,
                float minNormalDot = 0.1f) const;

            /// <summary>
            /// 接触情報をクリアする
            /// </summary>
            void ClearContacts()
            {
                m_contacts.clear();
            }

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

            my::observer_ptr<Transform> m_pTransform;
            my::observer_ptr<Rigidbody> m_pRigidbody;

            System::Physics::PxUniquePtr<physx::PxShape> m_pShape;
            System::Physics::PxUniquePtr<physx::PxMaterial> m_pMaterial;

            bool m_isTrigger;

            // 接触情報
            std::unordered_map<std::uintptr_t, std::vector<System::Physics::ContactPoint>> m_contacts;

        protected:
            [[nodiscard]] bool AttachShape();

            [[nodiscard]] static bool TryUpdateDimension(float& current, float value);
            [[nodiscard]] static bool TryUpdateDimension(DirectX::SimpleMath::Vector3& current,
                                                         const DirectX::SimpleMath::Vector3& value);

        private:
            void OnEnable() override;
            void OnDisable() override;

            void OnContactUpdate(std::uintptr_t contactId,
                                 std::span<const System::Physics::ContactPoint> contacts) override;
            void OnContactLost(std::uintptr_t contactId) override;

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
#endif
        };
    }  // namespace Component
}  // namespace Game
