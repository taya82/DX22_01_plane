//インクルード=================================================
#include "Renderer.h"

#include "Transform.h"
#include "engine/game/object/GameObject.h"
#include "engine/system/scene/Scene.h"

using Bounds = Game::Math::Bounds;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// シーンから登録を解除する
        /// </summary>
        Renderer::~Renderer()
        {
            if (const auto scene = GetScene())
            {
                scene->Unregister(*this);
            }
        }

        /// <summary>
        /// トランスフォームの取得とシーンへの登録を行う
        /// </summary>
        void Renderer::Initialize()
        {
            if (m_owner)
            {
                m_pTransform = m_owner->GetTransform();
                if (const auto scene = GetScene())
                {
                    scene->Register(*this);
                }

                m_ownerLayer = m_owner->GetLayer();
            }
        }

        /// <summary>
        /// シーンから登録を解除する
        /// </summary>
        void Renderer::Finalize()
        {
            if (const auto scene = GetScene())
            {
                scene->Unregister(*this);
            }
            m_pTransform.reset();
        }

        /// <summary>
        /// 描画が有効かどうかを判定する
        /// </summary>
        /// <returns>描画が有効な場合はtrue、それ以外はfalse</returns>
        bool Renderer::IsRenderEnabled() const
        {
            return IsExistence() && IsActiveInHierarchy() && m_owner && m_owner->IsExistence() && m_owner->IsInScene();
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
