//インクルード=================================================
#include "BoxCollider.h"

#include <PxPhysicsAPI.h>

#include "Rigidbody.h"
#include "Transform.h"

// API
#include "Engine/API/PhysicsManagerAPI.h"

#ifdef _DEBUG
    #include "Engine/System/Debug/Primitive.h"
#endif

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="owner">所属するゲームオブジェクト</param>
        BoxCollider::BoxCollider(Game::Object::GameObject& owner) :
            Collider(owner, Type::Box),
            m_size(1.0f, 1.0f, 1.0f)
        {}

        /// <summary>
        /// 必要なコンポーネントの追加とジオメトリの生成
        /// </summary>
        void BoxCollider::OnAwake()
        {
            Collider::OnAwake();

            if (!m_pRigidbody || !m_pMaterial)
            {
                return;
            }

            // PhysXのBoxGeometry作成（マテリアルはCollider::OnAwake()で生成済み）
            physx::PxBoxGeometry geometry(m_size.x * 0.5f, m_size.y * 0.5f, m_size.z * 0.5f);
            auto physics = API::Physics().GetPhysics();
            m_pShape.reset(physics ? physics->createShape(geometry, *m_pMaterial, true) : nullptr);

            if (!m_pShape)
            {
                return;
            }

            // オフセットとトリガー設定をPhysXに反映
            SetTrigger(false);
            SetCenterOffset({0.0f, 0.0f, 0.0f});

            // アクターへのアタッチと、それに伴う質量・慣性の再計算
            if (!AttachShape(*m_pShape))
            {
                m_pShape.reset();
            }
        }

        /// <summary>
        /// 形状ジオメトリを再計算する内部関数
        /// </summary>
        void BoxCollider::CalulateShapeGeometry()
        {
            if (m_pShape)
            {
                physx::PxBoxGeometry geometry(m_size.x * 0.5f, m_size.y * 0.5f, m_size.z * 0.5f);
                m_pShape->setGeometry(geometry);

                // 形状(体積配分)が変わったため、質量を維持したまま慣性テンソルを再計算する
                if (m_pRigidbody)
                {
                    m_pRigidbody->RefreshMassAndInertia();
                }
            }
        }

#ifdef _DEBUG
        /// <summary>
        /// PhysXの半サイズから箱の各辺の長さを求め、ワイヤーを描画する。
        /// </summary>
        /// <param name="geometry">PhysXが保持する形状</param>
        /// <param name="pose">形状のワールド姿勢</param>
        void BoxCollider::DrawDebugShape(const physx::PxGeometryHolder& geometry, const physx::PxTransform& pose) const
        {
            if (geometry.getType() != physx::PxGeometryType::eBOX)
            {
                return;
            }

            const auto halfExtents = geometry.box().halfExtents;
            SetDebugDrawState({halfExtents.x * 2.0f, halfExtents.y * 2.0f, halfExtents.z * 2.0f}, pose);
            System::Debug::Primitive::DrawWireBox(false);
        }
#endif
    }  // namespace Component
}  // namespace Game
