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

        /// <summary>
        /// 必要なコンポーネントの追加とジオメトリの生成
        /// </summary>
        void SphereCollider::Initialize()
        {
            Collider::Initialize();

            if (!m_pRigidbody || !m_pxMaterial)
            {
                return;
            }

            // PhysXのSphereGeometry作成（マテリアルはCollider::Initialize()で生成済み）
            physx::PxSphereGeometry geometry(m_radius);
            m_pxShape = API::Physics().CreateShape(geometry, *m_pxMaterial, true);

            if (!m_pxShape)
            {
                return;
            }

            SetTrigger(false);
            SetCenterOffset({0.0f, 0.0f, 0.0f});

            // アクターへのアタッチと、それに伴う質量・慣性の再計算
            if (!AttachShape())
            {
                m_pxShape->release();
                m_pxShape = nullptr;
            }
        }

        /// <summary>
        /// 形状ジオメトリを再計算する内部関数
        /// </summary>
        void SphereCollider::CalulateShapeGeometry()
        {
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