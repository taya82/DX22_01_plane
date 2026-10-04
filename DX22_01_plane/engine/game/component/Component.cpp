//インクルード=================================================
#include "Component.h"

#include "engine/game/scene/GameScene.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        Component::Component(my::observer_ptr<Scene::GameScene> scene) :
            Core::Behaviour(scene),
            m_activeInHierarchy(false)
        {}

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