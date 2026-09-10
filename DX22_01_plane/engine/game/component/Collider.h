#pragma once

#include <PxPhysicsAPI.h>
#include <SimpleMath.h>
#include <algorithm>
#include <functional>
#include <my/observer_ptr.h>
#include <optional>
#include <unordered_map>
#include <vector>

#include "Component.h"
#include "engine/common/TypeInfoMacro.h"
#include "engine/system/physics/IPhysicsEventReceiver.h"

namespace Game
{
    namespace Component
    {
        class Transform;
        class Rigidbody;

        /// <summary>
        /// 当たり判定を表現する基底クラス
        /// 摩擦・反発係数(PxMaterial)は接触面の性質であるため、Rigidbodyではなくここで生成・保持する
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

            [[nodiscard]] auto GetType() const -> Type
            {
                return m_type;
            }

            [[nodiscard]] auto GetStaticfriction() const -> float
            {
                return m_pxMaterial ? m_pxMaterial->getStaticFriction() : 0.0f;
            }

            [[nodiscard]] auto GetDynamicfriction() const -> float
            {
                return m_pxMaterial ? m_pxMaterial->getDynamicFriction() : 0.0f;
            }

            [[nodiscard]] auto GetRestitution() const -> float
            {
                return m_pxMaterial ? m_pxMaterial->getRestitution() : 0.0f;
            }

            [[nodiscard]] auto GetCenterOffset() const -> DirectX::SimpleMath::Vector3
            {
                const auto position = m_pxShape ? m_pxShape->getLocalPose().p : physx::PxVec3(0.0f);
                return {position.x, position.y, position.z};
            }

            // --- セッター ---

            void SetTrigger(bool isTrigger)
            {
                if (m_isTrigger != isTrigger)
                {
                    ClearContacts();
                }
                m_isTrigger = isTrigger;

                if (m_pxShape)
                {
                    // 先に現在の種類を解除し、TriggerとSimulationが同時に有効になるのを防ぐ。
                    m_pxShape->setFlag(
                        isTrigger ? physx::PxShapeFlag::eSIMULATION_SHAPE : physx::PxShapeFlag::eTRIGGER_SHAPE,
                        false);
                    m_pxShape->setFlag(
                        isTrigger ? physx::PxShapeFlag::eTRIGGER_SHAPE : physx::PxShapeFlag::eSIMULATION_SHAPE,
                        true);
                }
            }

            void SetCenterOffset(const DirectX::SimpleMath::Vector3& offset)
            {
                if (m_pxShape)
                {
                    auto localPose = m_pxShape->getLocalPose();
                    localPose.p    = physx::PxVec3(offset.x, offset.y, offset.z);
                    m_pxShape->setLocalPose(localPose);
                }
            }

            void SetStaticFriction(float friction)
            {
                if (m_pxMaterial)
                {
                    float f = std::clamp(friction, 0.0f, 1.0f);
                    m_pxMaterial->setStaticFriction(f);
                }
            }

            void SetDynamicFriction(float friction)
            {
                if (m_pxMaterial)
                {
                    float f = std::clamp(friction, 0.0f, 1.0f);
                    m_pxMaterial->setDynamicFriction(f);
                }
            }

            void SetRestitution(float restitution)
            {
                if (m_pxMaterial)
                {
                    m_pxMaterial->setRestitution(std::max(restitution, 0.0f));
                }
            }

        protected:
            Type m_type;

            my::observer_ptr<Transform> m_pTransform;
            my::observer_ptr<Rigidbody> m_pRigidbody;

            physx::PxShape* m_pxShape       = nullptr;
            physx::PxMaterial* m_pxMaterial = nullptr;
            bool m_isTrigger;

            // 接触情報
            std::unordered_map<std::uintptr_t, std::vector<System::Physics::ContactPoint>> m_contacts;

        protected:
            [[nodiscard]] bool AttachShape();

            [[nodiscard]] static bool TryUpdateDimension(float& current, float value);
            [[nodiscard]] static bool TryUpdateDimension(DirectX::SimpleMath::Vector3& current,
                                                         const DirectX::SimpleMath::Vector3& value);

        private:
            void OnContactUpdate(std::uintptr_t contactId,
                                 std::span<const System::Physics::ContactPoint> contacts) override;
            void OnContactLost(std::uintptr_t contactId) override;

            void OnEnable() override;
            void OnDisable() override;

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
