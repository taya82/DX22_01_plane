//インクルード=================================================
#include "Collider.h"

#include "Rigidbody.h"
#include "Transform.h"
#include "engine/game/object/GameObject.h"

//API
#include "engine/api/PhysicsManagerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        Collider::Collider(Type type) :
            m_type(type)
        {}

        /// <summary>
        /// 必要なコンポーネントの追加とマテリアルの生成
        /// </summary>
        void Collider::Initialize()
        {
            if (!m_owner)
            {
                return;
            }

            m_pTransform = m_owner->transform();
            m_pRigidbody = m_owner->FindComponent<Rigidbody>();
            if (!m_pRigidbody)
            {
                // Rigidbodyがアタッチされていなかったら強制的にアタッチする
                m_pRigidbody = m_owner->AddComponent<Rigidbody>();
            }

            // マテリアルの作成（形状に依存しないためここで生成できる）
            if (auto physics = API::Physics().physics())
            {
                m_pxMaterial = physics->createMaterial(0.5f, 0.5f, 0.5f);
            }
        }

        /// <summary>
        /// シェイプとマテリアルの後片付けの後片付け
        /// </summary>
        void Collider::Finalize()
        {
            // アクター（剛体）からShapeを取り外す
            if (m_pxShape)
            {
                m_pxShape->userData = nullptr;

                if (physx::PxRigidActor* actor = m_pxShape->getActor())
                {
                    actor->detachShape(*m_pxShape);
                }

                m_pxShape->release();
                m_pxShape = nullptr;
            }

            if (m_pxMaterial)
            {
                m_pxMaterial->release();
                m_pxMaterial = nullptr;
            }
        }

        /// <summary>
        /// コライダーが有効化されたときの処理
        /// </summary>
        void Collider::OnEnable()
        {
            if (m_pxShape)
            {
                // 物理演算とレイキャストの対象に復帰
                m_pxShape->setFlag(physx::PxShapeFlag::eSIMULATION_SHAPE, !m_isTrigger);
                m_pxShape->setFlag(physx::PxShapeFlag::eTRIGGER_SHAPE, m_isTrigger);
                m_pxShape->setFlag(physx::PxShapeFlag::eSCENE_QUERY_SHAPE, true);
            }
        }

        /// <summary>
        /// コライダーが無効化されたときの処理
        /// </summary>
        void Collider::OnDisable()
        {
            if (m_pxShape)
            {
                // 物理演算（衝突判定）から除外
                m_pxShape->setFlag(physx::PxShapeFlag::eSIMULATION_SHAPE, false);
                m_pxShape->setFlag(physx::PxShapeFlag::eTRIGGER_SHAPE, false);
                // レイキャスト（Raycast）などのシーンクエリから除外
                m_pxShape->setFlag(physx::PxShapeFlag::eSCENE_QUERY_SHAPE, false);
            }
        }

        /// <summary>
        /// 生成済みの m_pxShape を Rigidbody のアクターにアタッチし、
        /// 形状が増えたことに伴う質量・慣性の再計算をRigidbodyに依頼する内部関数
        /// </summary>
        void Collider::AttachShape()
        {
            if (!m_pRigidbody || !m_pxShape)
            {
                return;
            }

            auto actor = m_pRigidbody->pxRigidDynamic();
            if (!actor)
            {
                return;
            }

            m_pxShape->userData = this;
            actor->attachShape(*m_pxShape);

            // 形状が増えたことで質量分布が変わるため、現在の質量を維持したまま慣性テンソルを再計算する
            m_pRigidbody->RefreshMassAndInertia();
        }
    }  // namespace Component
}  // namespace Game