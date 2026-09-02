//インクルード=================================================
#include "BoxCollider.h"

#include "Rigidbody.h"
#include "Transform.h"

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
        BoxCollider::BoxCollider() :
            Collider(Type::Box),
            m_size(1.0f, 1.0f, 1.0f)
        {}

        void BoxCollider::Initialize()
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

            // PhysXのBoxGeometry作成
            physx::PxBoxGeometry geometry(m_size.x * 0.5f, m_size.y * 0.5f, m_size.z * 0.5f);

            // Shapeの作成（マテリアルはCollider::Initialize()で生成済み）
            m_pxShape = physics->createShape(geometry, *m_pxMaterial, true);

            // オフセットとトリガー設定をPhysXに反映
            SetTrigger(false);
            SetCenterOffset({0.0f, 0.0f, 0.0f});

            // アクターへのアタッチと、それに伴う質量・慣性の再計算
            AttachShape();
        }

        void BoxCollider::SetSize(const DirectX::SimpleMath::Vector3& size)
        {
            m_size = size;
            if (m_pxShape)
            {
                physx::PxBoxGeometry geometry(m_size.x * 0.5f, m_size.y * 0.5f, m_size.z * 0.5f);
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