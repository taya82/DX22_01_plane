//インクルード=================================================
#include "SphereCollider.h"

#include <PxPhysicsAPI.h>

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
        /// <param name="scene">所属するシーン</param>
        SphereCollider::SphereCollider(my::observer_ptr<Scene::GameScene> scene) :
            Collider(scene, Type::Sphere),
            m_radius(1.0f)
        {}

        /// <summary>
        /// 必要なコンポーネントの追加とジオメトリの生成
        /// </summary>
        void SphereCollider::Initialize()
        {
            Collider::Initialize();

            if (!m_pRigidbody || !m_pMaterial)
            {
                return;
            }

            // PhysXのSphereGeometry作成（マテリアルはCollider::Initialize()で生成済み）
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
            if (!AttachShape())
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
    }  // namespace Component
}  // namespace Game
