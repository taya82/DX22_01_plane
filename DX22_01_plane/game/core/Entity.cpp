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
            m_isActive = true;
            OnEnable();
        }

        /// <summary>
        /// エンティティを無効にする
        /// </summary>
        void Entity::Deactivation()
        {
            OnDisable();
            m_isActive = false;
        }
    }  // namespace Core
}  // namespace Game