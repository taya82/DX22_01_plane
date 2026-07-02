//インクルード=================================================
#include "Behaviour.h"

namespace Game
{
    namespace Core
    {
        /// <summary>
        /// デフォルトデストラクタ
        /// </summary>
        Behaviour::~Behaviour() = default;

        /// <summary>
        /// このオブジェクト自身を有効にする
        /// </summary>
        void Behaviour::Activation()
        {
            if (m_isActive)
            {
                return;
            }

            m_isActive = true;
            OnActiveChanged(true);
        }

        /// <summary>
        /// このオブジェクト自身を無効にする
        /// </summary>
        void Behaviour::Deactivation()
        {
            if (!m_isActive)
            {
                return;
            }

            m_isActive = false;
            OnActiveChanged(false);
        }

        /// <summary>
        /// このオブジェクト自身の有効状態が変更されたときに呼ばれる内部関数
        /// </summary>
        /// <param name="active">新しい有効状態</param>
        void Behaviour::OnActiveChanged(bool active)
        {
            if (active)
            {
                OnEnable();
            }
            else
            {
                OnDisable();
            }
        }
    }  // namespace Core
}  // namespace Game