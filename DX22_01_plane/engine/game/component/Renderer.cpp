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
        /// トランスフォームの取得
        /// </summary>
        void Renderer::Initialize()
        {
            if (m_owner)
            {
                m_pTransform = m_owner->GetTransform();
            }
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