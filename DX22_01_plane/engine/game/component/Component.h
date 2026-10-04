#pragma once

#include <my/observer_ptr.h>

#include "engine/common/TypeInfoMacro.h"
#include "engine/game/core/Behaviour.h"

namespace Game
{
    namespace Scene
    {
        class GameScene;
    }
    namespace Object
    {
        class GameObject;
    }

    namespace Component
    {
        /// <summary>
        /// コンポーネントの基底クラス
        /// </summary>
        class Component : public Core::Behaviour
        {
            TYPE_INFO(Component, &Core::Behaviour::s_typeInfo);

        public:
            Component(my::observer_ptr<Scene::GameScene> scene);

            // 自身と owner の有効状態をもとに、実際に動作可能かどうかを再計算する
            void RefreshActiveInHierarchy();

            /// <summary>
            /// owner の状態も含めて、このコンポーネントが実際に有効かどうかを取得する
            /// </summary>
            /// <returns>
            /// 自身が有効で、かつ owner の GameObject も有効であれば true
            /// </returns>
            [[nodiscard]] bool IsActiveInHierarchy() const
            {
                return m_activeInHierarchy;
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetOwner(this auto& self)
            {
                return my::observer_ptr(self.m_owner);
            }

            // --- セッター ---

            void SetOwner(my::observer_ptr<Game::Object::GameObject> owner)
            {
                m_owner = owner;
                RefreshActiveInHierarchy();
            }

        protected:
            my::observer_ptr<Game::Object::GameObject> m_owner;

        protected:
            void OnActiveChanged() override
            {
                RefreshActiveInHierarchy();
            }

        private:
            bool m_activeInHierarchy;
        };
    }  // namespace Component
}  // namespace Game