//インクルード=================================================
#include "WheelCollider.h"

#include <PxPhysicsAPI.h>
#include <extensions/PxCustomGeometryExt.h>
#include <geometry/PxCustomGeometry.h>

#include "Rigidbody.h"

// API
#include "engine/api/PhysicsManagerAPI.h"

namespace Game
{
    namespace Component
    {
        // PxCustomGeometryはコールバックを所有しないため、WheelCollider側で寿命を管理する。
        struct WheelCollider::CylinderData
        {
            // heightは半幅ではなく全幅。axis=0で車軸をローカルXに合わせる。
            CylinderData(float width, float radius) :
                callbacks(width, radius, 0, 0.0f)
            {}

            physx::PxCustomGeometryExt::CylinderCallbacks callbacks;
        };

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        WheelCollider::WheelCollider() :
            Collider(Type::Wheel),
            m_radius(0.5f),
            m_width(0.3f)
        {}

        /// <summary>
        /// 円柱データが破棄される前に、残っているシェイプを解放する
        /// </summary>
        WheelCollider::~WheelCollider()
        {
            // 通常はFinalize済み。未解放の場合もコールバックより先にシェイプを片付ける。
            if (m_pShape || m_pMaterial)
            {
                Collider::Finalize();
            }
        }

        /// <summary>
        /// 必要なコンポーネントの追加とジオメトリの生成
        /// </summary>
        void WheelCollider::Initialize()
        {
            if (m_pShape)
            {
                return;
            }

            Collider::Initialize();

            if (!m_pRigidbody || !m_pMaterial)
            {
                return;
            }

            m_pMaterial->setRestitutionCombineMode(physx::PxCombineMode::eMIN);

            // 円柱用の接触計算を利用する。
            m_cylinderData = std::make_unique<CylinderData>(m_width, m_radius);
            const physx::PxCustomGeometry geometry(m_cylinderData->callbacks);
            auto physics = API::Physics().GetPhysics();
            m_pShape.reset(physics ? physics->createShape(geometry, *m_pMaterial, true) : nullptr);

            if (!m_pShape)
            {
                m_cylinderData.reset();
                return;
            }

            SetTrigger(false);
            SetCenterOffset({0.0f, 0.0f, 0.0f});

            // タイヤ自身の剛体へアタッチし、通常接触と質量・慣性の計算に使う。
            if (!AttachShape())
            {
                m_pShape->userData = nullptr;
                m_pShape.reset();
                m_cylinderData.reset();
            }
        }

        /// <summary>
        /// シェイプとマテリアルを解放してから、円柱データを破棄する
        /// </summary>
        void WheelCollider::Finalize()
        {
            Collider::Finalize();
            m_cylinderData.reset();
        }

        /// <summary>
        /// 円柱の半径と全幅を更新し、質量・慣性を再計算する内部関数
        /// </summary>
        void WheelCollider::CalulateShapeGeometry()
        {
            if (!m_pShape || !m_cylinderData)
            {
                return;
            }

            m_cylinderData->callbacks.setHeight(m_width);
            m_cylinderData->callbacks.setRadius(m_radius);

            // コールバックの値を変えるだけでなく、シェイプへ再設定して境界の更新を通知する。
            const physx::PxCustomGeometry geometry(m_cylinderData->callbacks);
            m_pShape->setGeometry(geometry);
            if (m_pRigidbody)
            {
                m_pRigidbody->RefreshMassAndInertia();
            }
        }
    }  // namespace Component
}  // namespace Game
