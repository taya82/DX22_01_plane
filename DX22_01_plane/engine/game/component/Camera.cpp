//インクルード=================================================
#include "Camera.h"

#include "engine/game/object/GameObject.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        Camera::Camera() :
            m_lookAt(DSMath::Vector3(0.0f, 0.0f, 1.0f))
        {}

        /// <summary>
        /// トランスフォームの取得
        /// </summary>
        void Camera::Initialize()
        {
            if (m_owner)
            {
                m_pTransform = m_owner->GetTransform();
            }
        }
    }  // namespace Component
}  // namespace Game