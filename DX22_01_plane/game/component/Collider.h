#pragma once

#include <PxPhysicsAPI.h>
#include <SimpleMath.h>
#include <algorithm>
#include <functional>
#include <my/observer_ptr.h>
#include <my/type_info.h>

#include "Component.h"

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
        class Collider : public Component
        {
        public:
            // コライダーの種類
            enum class Type
            {
                Sphere,
                Box,
            };

        protected:
            Type m_type;

            my::observer_ptr<Transform> m_pTransform;
            my::observer_ptr<Rigidbody> m_pRigidbody;

            physx::PxShape* m_pxShape       = nullptr;
            physx::PxMaterial* m_pxMaterial = nullptr;

        protected:
            void AttachShape();

        public:
            // クラスごとの型情報
            static inline const my::type_info s_typeInfo {&Component::s_typeInfo};

        public:
            explicit Collider(Type type);

            // 衝突・トリガー時のコールバック
            std::function<void(my::observer_ptr<Collider>)> onCollisionEnter;
            std::function<void(my::observer_ptr<Collider>)> onTriggerEnter;

            void Initialize() override;
            void Finalize() override;

            /// <summary>
            /// トリガーモードかどうかを返す
            /// </summary>
            /// <returns>トリガーモードであればtrue、そうでなければfalse</returns>
            [[nodiscard]] bool IsTrigger() const
            {
                return m_pxShape && m_pxShape->getFlags().isSet(physx::PxShapeFlag::eTRIGGER_SHAPE);
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] auto typeInfo() const -> const my::type_info& override
            {
                return Collider::s_typeInfo;
            }

            [[nodiscard]] auto type() const -> Type
            {
                return m_type;
            }

            [[nodiscard]] auto staticfriction() const -> float
            {
                return m_pxMaterial ? m_pxMaterial->getStaticFriction() : 0.0f;
            }

            [[nodiscard]] auto dynamicfriction() const -> float
            {
                return m_pxMaterial ? m_pxMaterial->getDynamicFriction() : 0.0f;
            }

            [[nodiscard]] auto restitution() const -> float
            {
                return m_pxMaterial ? m_pxMaterial->getRestitution() : 0.0f;
            }

            [[nodiscard]] auto pxShape() const -> physx::PxShape*
            {
                return m_pxShape;
            }

            [[nodiscard]] auto pxMaterial() const -> physx::PxMaterial*
            {
                return m_pxMaterial;
            }

            // --- セッター ---

            void SetTrigger(bool isTrigger)
            {
                if (m_pxShape)
                {
                    m_pxShape->setFlag(physx::PxShapeFlag::eSIMULATION_SHAPE, !isTrigger);
                    m_pxShape->setFlag(physx::PxShapeFlag::eTRIGGER_SHAPE, isTrigger);
                }
            }

            void SetCenterOffset(const DirectX::SimpleMath::Vector3& offset)
            {
                if (m_pxShape)
                {
                    physx::PxTransform localPose(physx::PxVec3(offset.x, offset.y, offset.z));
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
        };
    }  // namespace Component
}  // namespace Game