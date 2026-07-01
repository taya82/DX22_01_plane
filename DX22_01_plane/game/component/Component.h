#pragma once

#include <my/observer_ptr.h>
#include <my/type_info.h>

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
        protected:
            my::observer_ptr<Game::Object::GameObject> m_owner;

        public:
            // クラスごとの型情報
            static inline const my::type_info s_typeInfo {&Core::Entity::s_typeInfo};

        public:
            // --- ゲッター ---

            
            [[nodiscard]] virtual auto typeInfo() const -> const my::type_info&
            {
                return Component::s_typeInfo;
            }

            
            [[nodiscard]] auto owner(this auto& self)
            {
                return my::observer_ptr(self.m_owner);
            }

            // --- セッター ---

            void SetOwner(my::observer_ptr<Game::Object::GameObject> owner)
            {
                m_owner = owner;
            }
        };
    }  // namespace Component
}  // namespace Game