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

        /// <summary>
        /// 必要なコンポーネントの追加とジオメトリの生成
        /// </summary>
        void BoxCollider::Initialize()
        {
            Collider::Initialize();

            if (!m_pRigidbody || !m_pxMaterial)
            {
                return;
            }

            // PhysXのBoxGeometry作成（マテリアルはCollider::Initialize()で生成済み）
            physx::PxBoxGeometry geometry(m_size.x * 0.5f, m_size.y * 0.5f, m_size.z * 0.5f);
            m_pxShape = API::Physics().CreateShape(geometry, *m_pxMaterial, true);

            if (!m_pxShape)
            {
                return;
            }

            // オフセットとトリガー設定をPhysXに反映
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
        void BoxCollider::CalulateShapeGeometry()
        {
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