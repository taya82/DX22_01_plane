//インクルード=================================================
#include "Renderer.h"

#include "Engine/Game/Object/GameObject.h"
#include "Transform.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// トランスフォームと所属レイヤーの取得
        /// </summary>
        void Renderer::OnAwake()
        {
            if (m_owner)
            {
                m_pTransform = m_owner->GetTransform();

                m_ownerLayer = m_owner->GetLayer();
            }
        }

        /// <summary>
        /// 描画に使用する参照を解除する
        /// </summary>
        void Renderer::OnDestroy()
        {
            Deactivation();
            m_pTransform.reset();
            Component::OnDestroy();
        }

        /// <summary>
        /// 描画が有効かどうかを判定する
        /// </summary>
        /// <returns>描画が有効な場合はtrue、それ以外はfalse</returns>
        bool Renderer::IsRenderEnabled() const
        {
            return m_pTransform && IsExistence() && IsActiveInHierarchy() && m_owner && m_owner->IsExistence() && m_owner->IsInScene();
        }

        /// <summary>
        /// ワールド空間での描画範囲を計算する内部関数
        /// </summary>
        /// <returns>ワールド空間での描画範囲</returns>
        Common::Math::Bounds Renderer::CalculateWorldBounds() const
        {
            if (!m_pTransform)
            {
                return m_localBounds;
            }
            return m_localBounds.Transform(m_pTransform->GetWorldMatrix());
        }
    }  // namespace Component
}  // namespace Game
