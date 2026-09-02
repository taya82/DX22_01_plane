//インクルード=================================================
#include "SphereCollider.h"

#include "Rigidbody.h"

// API
#include "engine/api/PhysicsManagerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        SphereCollider::SphereCollider() :
            Collider(Type::Sphere),
            m_radius(1.0f)
        {}

        void SphereCollider::Initialize()
        {
            Collider::Initialize();

            auto physics = API::Physics().GetPhysics();
            if (!physics || !m_pRigidbody || !m_pxMaterial)
            {
                return;
            }

            auto actor = m_pRigidbody->GetPXRigidDynamic();
            if (!actor)
            {
                return;
            }

            // PhysXのSphereGeometry作成（マテリアルはCollider::Initialize()で生成済み）
            physx::PxSphereGeometry geometry(m_radius);
            m_pxShape = physics->createShape(geometry, *m_pxMaterial, true);

            SetTrigger(false);
            SetCenterOffset({0.0f, 0.0f, 0.0f});

            // アクターへのアタッチと、それに伴う質量・慣性の再計算
            AttachShape();
        }

        void SphereCollider::SetRadius(float radius)
        {
            m_radius = radius;
            if (m_pxShape)
            {
                physx::PxSphereGeometry geometry(m_radius);
                m_pxShape->setGeometry(geometry);

                // 形状(体積配分)が変わったため、質量を維持したまま慣性テンソルを再計算する
                if (m_pRigidbody)
                {
                    m_pRigidbody->RefreshMassAndInertia();
                }
            }
        }
    }  // namespace Component
}  // namespace Game