//インクルード=================================================
#include "WheelVisual.h"

#include <iostream>

#include "MeshRenderer.h"
#include "Transform.h"
#include "Wheel.h"
#include "WheelCollider.h"
#include "engine/game/object/GameObject.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="owner">所属するゲームオブジェクト</param>
        /// <param name="wheels">参照する車輪の配列</param>
        /// <param name="nodeNames">車輪のノード名配列</param>
        /// <param name="modelScale">モデルのスケール</param>
        WheelVisual::WheelVisual(Game::Object::GameObject& owner,
                                 const WheelArray& wheels,
                                 const NodeNames& nodeNames,
                                 float modelScale) :
            Component(owner),
            m_wheels(wheels),
            m_nodeNames(nodeNames),
            m_modelScale(modelScale)
        {
            m_wheelNodeIndices.fill(INVALID_NODE_INDEX);
        }

        /// <summary>
        /// 所有者のMeshRendererを取得し、車輪ノードの補正行列を準備する
        /// </summary>
        void WheelVisual::OnAwake()
        {
            if (!m_owner)
            {
                return;
            }

            m_pMeshRenderer = m_owner->FindComponent<MeshRenderer>();
            InitializeWheelNodes();
        }

        /// <summary>
        /// 車輪やレンダラーを破棄する前に参照を解放する
        /// </summary>
        void WheelVisual::OnDestroy()
        {
            Deactivation();
            m_pMeshRenderer.reset();
            m_wheels.fill(nullptr);
            m_wheelNodeIndices.fill(INVALID_NODE_INDEX);
            Component::OnDestroy();
        }

        /// <summary>
        /// コライダーの位置・操舵と、数値で管理するタイヤの回転をモデルへ反映する。
        /// </summary>
        void WheelVisual::LateUpdate()
        {
            if (!m_pMeshRenderer || !m_owner)
            {
                return;
            }
            const auto transform  = m_owner->GetTransform();
            const auto bodyMatrix = DSMath::Matrix::CreateFromQuaternion(transform->GetRotationQuaternion())
                                    * DSMath::Matrix::CreateTranslation(transform->GetPosition());
            for (std::size_t i = 0; i < m_wheels.size(); ++i)
            {
                if (!m_wheels[i] || !m_wheels[i]->GetCollider() || m_wheelNodeIndices[i] == INVALID_NODE_INDEX)
                {
                    continue;
                }
                const auto spin = DSMath::Matrix::CreateRotationX(m_wheels[i]->GetState().rotationAngle);
                m_pMeshRenderer->SetNodeWorldMatrix(
                    m_wheelNodeIndices[i],
                    m_wheelMeshToBody[i] * spin * m_wheels[i]->GetCollider()->GetLocalMatrix() * bodyMatrix);
            }
        }

        /// <summary>
        /// 車輪ノードのインデックスと、タイヤ中心への位置・サイズ補正を取得する内部関数
        /// </summary>
        void WheelVisual::InitializeWheelNodes()
        {
            m_wheelNodeIndices.fill(INVALID_NODE_INDEX);

            if (!m_pMeshRenderer)
            {
                return;
            }

            for (std::size_t i = 0; i < m_nodeNames.size(); ++i)
            {
                const auto nodeIndex = m_pMeshRenderer->FindNodeIndex(m_nodeNames[i]);
                if (!nodeIndex)
                {
                    std::cout << "車輪のノードが見つかりません: " << m_nodeNames[i] << std::endl;
                    continue;
                }

                const auto initial = m_pMeshRenderer->GetNodeInitialModelMatrix(*nodeIndex);
                const auto bounds  = m_pMeshRenderer->GetNodeLocalBounds(*nodeIndex);
                if (!initial || !bounds)
                {
                    continue;
                }

                m_wheelNodeIndices[i] = *nodeIndex;
                m_wheelMeshToBody[i]  = *initial * DSMath::Matrix::CreateScale(m_modelScale);
                // モデルの原点ではなく、車輪形状の中心をコライダーの中心に合わせる。
                m_wheelMeshToBody[i].Translation(
                    -DSMath::Vector3::TransformNormal(bounds->center, m_wheelMeshToBody[i]));
                m_pMeshRenderer->SetNodeLocalMatrix(*nodeIndex, DSMath::Matrix::Identity);
            }
        }
    }  // namespace Component
}  // namespace Game
