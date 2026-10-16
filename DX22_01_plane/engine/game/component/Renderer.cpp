//インクルード=================================================
#include "Renderer.h"

#include "Transform.h"
#include "engine/game/object/GameObject.h"

using Bounds = Game::Math::Bounds;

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
        /// ワールド空間での当たり判定の境界を計算する内部関数
        /// </summary>
        /// <returns>ワールド空間での当たり判定の境界</returns>
        Bounds Renderer::CalculateWorldBounds() const
        {
            DirectX::BoundingBox localBB = m_localBounds;
            DirectX::BoundingBox worldBB = localBB;
            // Transformを使ってワールド空間へ変換
            if (m_pTransform)
            {
                localBB.Transform(worldBB, m_pTransform->GetWorldMatrix());
            }
            return Bounds(worldBB.Center, worldBB.Extents);
        }
    }  // namespace Component
}  // namespace Game
