//インクルード=================================================
#include "DirectionalLight.h"

#include "engine/game/object/GameObject.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 平行光源の初期化
        /// </summary>
        void DirectionalLight::OnAwake()
        {
            m_data.enable    = TRUE;
            m_data.direction = DSMath::Vector4(0.5f, -1.0f, 0.3f, 0.0f);
            m_data.diffuse   = DSMath::Color(1.5f, 1.5f, 1.5f, 1.0f);
            m_data.ambient   = DSMath::Color(0.2f, 0.15f, 0.25f, 1.0f);
        }

        /// <summary>
        /// 所属シーンで描画に使用できるか判定する
        /// </summary>
        bool DirectionalLight::IsRenderEnabled() const
        {
            return m_data.enable && IsExistence() && IsActiveInHierarchy()
                && m_owner && m_owner->IsExistence() && m_owner->IsInScene();
        }
    }  // namespace Component
}  // namespace Game
