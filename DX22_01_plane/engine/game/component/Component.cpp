//インクルード=================================================
#include "Component.h"


#include "engine/game/object/GameObject.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        Component::Component(Game::Object::GameObject& owner) :
            Core::Behaviour(owner.GetScene()),
            m_owner(&owner),
            m_activeInHierarchy(false)
        {}

        /// <summary>
        /// コンポーネントが破棄されるときに呼び出される関数
        /// </summary>
        void Component::OnDestroy()
        {
            Core::Behaviour::OnDestroy();

            m_owner->DestroyComponent(GetId());
        }

        /// <summary>
        /// 自身と owner の有効状態をもとに、実際に動作可能かどうかを再計算する
        /// </summary>
        void Component::RefreshActiveInHierarchy()
        {
            const bool nextActive = IsActive() && m_owner && m_owner->IsActive();

            if (m_activeInHierarchy == nextActive)
            {
                return;
            }

            m_activeInHierarchy = nextActive;

            if (m_activeInHierarchy)
            {
                OnEnable();
            }
            else
            {
                OnDisable();
            }
        }

        /// <summary>
        /// コンポーネントの有効状態が変更されたときに呼び出される内部関数
        /// </summary>
        void Component::ActiveChanged()
        {
            RefreshActiveInHierarchy();
        }
    }  // namespace Component
}  // namespace Game