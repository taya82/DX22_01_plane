//インクルード=================================================
#include "Behaviour.h"

namespace System
{
    namespace Object
    {
        /// <summary>
        /// デフォルトデストラクタ
        /// </summary>
        Behaviour::~Behaviour() = default;

        /// <summary>
        /// 自身を有効にし、所有するコンポーネントへ状態を反映する
        /// </summary>
        void Behaviour::Activation()
        {
            if (m_isActive)
            {
                return;
            }

            m_isActive = true;
            OnEnable();
        }

        /// <summary>
        /// 自身を無効にし、所有するコンポーネントへ状態を反映する
        /// </summary>
        void Behaviour::Deactivation()
        {
            if (!m_isActive)
            {
                return;
            }

            m_isActive = false;
            OnDisable();
        }
    }  // namespace Object
}  // namespace System