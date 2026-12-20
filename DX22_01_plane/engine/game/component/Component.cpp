//インクルード=================================================
#include "Component.h"

#include "Engine/Game/Object/GameObject.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        Component::Component(Game::Object::GameObject& owner) :
            System::Object::Behaviour(owner.GetScene()),
            m_owner(&owner),
            m_activeInHierarchy(false)
        {}

        /// <summary>
        /// 自身の参照を所有者のコンポーネント一覧から取り除く
        /// </summary>
        Component::~Component()
        {
            if (m_owner)
            {
                m_owner->DetachComponent(this);
            }
        }

        /// <summary>
        /// コンポーネントが破棄されるときに呼び出される関数
        /// </summary>
        void Component::OnDestroy()
        {
            Deactivation();
        }

        /// <summary>
        /// 自身を有効にし、所有者を含めた実行可能状態を再計算する
        /// </summary>
        void Component::Activation()
        {
            if (m_isActive)
            {
                return;
            }

            m_isActive = true;
            RefreshActiveInHierarchy();
        }

        /// <summary>
        /// 自身を無効にし、実行可能状態を再計算する
        /// </summary>
        void Component::Deactivation()
        {
            if (!m_isActive)
            {
                return;
            }

            m_isActive = false;
            RefreshActiveInHierarchy();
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
    }  // namespace Component
}  // namespace Game
