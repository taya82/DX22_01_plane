//インクルード=================================================
#include "SphereCollider.h"

#include <PxPhysicsAPI.h>

#include "Rigidbody.h"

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
        SphereCollider::SphereCollider(Game::Object::GameObject& owner) :
            Collider(owner, Type::Sphere),
            m_radius(1.0f)
        {}

        /// <summary>
        /// 必要なコンポーネントの追加とジオメトリの生成
        /// </summary>
        void SphereCollider::OnAwake()
        {
            Collider::OnAwake();

            if (!m_pRigidbody || !m_pMaterial)
            {
                return;
            }

            // PhysXのSphereGeometry作成（マテリアルはCollider::OnAwake()で生成済み）
            physx::PxSphereGeometry geometry(m_radius);
            auto physics = API::Physics().GetPhysics();
            m_pShape.reset(physics ? physics->createShape(geometry, *m_pMaterial, true) : nullptr);

            if (!m_pShape)
            {
                return;
            }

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
        void SphereCollider::CalulateShapeGeometry()
        {
            if (m_pShape)
            {
                physx::PxSphereGeometry geometry(m_radius);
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
        /// PhysXの半径に合わせて球のワイヤーを描画する。
        /// </summary>
        /// <param name="geometry">PhysXが保持する形状</param>
        /// <param name="pose">形状のワールド姿勢</param>
        void SphereCollider::DrawDebugShape(const physx::PxGeometryHolder& geometry, const physx::PxTransform& pose) const
        {
            if (geometry.getType() != physx::PxGeometryType::eSPHERE)
            {
                return;
            }

            const float radius = geometry.sphere().radius;
            SetDebugDrawState({radius, radius, radius}, pose);
            System::Debug::Primitive::DrawWireSphere(false);
        }
#endif
    }  // namespace Component
}  // namespace Game
