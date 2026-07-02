#pragma once

#include <my/observer_ptr.h>

#include "common/TypeInfoMacro.h"
#include "game/core/Entity.h"

namespace Game
{
    namespace Object
    {
        class GameObject;
    }

    namespace Component
    {
        /// <summary>
        /// コンポーネントの基底クラス
        /// </summary>
        class Component : public Core::Entity
        {
            TYPE_INFO(Component, &Core::Entity::s_typeInfo);

        private:
            bool m_activeInHierarchy;

        protected:
            my::observer_ptr<Game::Object::GameObject> m_owner;

        protected:
            void OnActiveChanged(bool active) override
            {
                RefreshActiveInHierarchy();
            }

        public:
            Component();

            void RefreshActiveInHierarchy();

            /// <summary>
            ///
            /// </summary>
            /// <returns></returns>
            [[nodiscard]] bool IsActiveInHierarchy() const
            {
                return m_activeInHierarchy;
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] auto owner(this auto& self)
            {
                return my::observer_ptr(self.m_owner);
            }

            // --- セッター ---

            void SetOwner(my::observer_ptr<Game::Object::GameObject> owner)
            {
                m_owner = owner;
                RefreshActiveInHierarchy();
            }
        };
    }  // namespace Component
}  // namespace Game