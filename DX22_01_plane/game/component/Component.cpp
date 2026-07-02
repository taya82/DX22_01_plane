//インクルード=================================================
#include "Component.h"

#include "game/object/GameObject.h"

namespace Game
{
    namespace Component
    {
        Component::Component() :
            m_activeInHierarchy(false)
        {}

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