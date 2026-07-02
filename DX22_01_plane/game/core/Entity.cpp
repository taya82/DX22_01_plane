//インクルード=================================================
#include "Entity.h"

namespace Game
{
    namespace Core
    {
        /// <summary>
        /// デフォルトデストラクタ
        /// </summary>
        Entity::~Entity() = default;

        /// <summary>
        /// エンティティを有効にする
        /// </summary>
        void Entity::Activation()
        {
            if (m_isActive)
            {
                return;
            }

            m_isActive = true;
            OnActiveChanged(true);
        }

        /// <summary>
        /// エンティティを無効にする
        /// </summary>
        void Entity::Deactivation()
        {
            if (!m_isActive)
            {
                return;
            }

            m_isActive = false;
            OnActiveChanged(false);
        }

        /// <summary>
        /// エンティティの有効状態が変更されたときに呼ばれる内部関数
        /// </summary>
        /// <param name="active">新しい有効状態</param>
        void Entity::OnActiveChanged(bool active)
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