#pragma once

#include <my/observer_ptr.h>

#include "engine/common/TypeInfoMacro.h"
#include "engine/system/object/Behaviour.h"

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
        class Component : public System::Object::Behaviour
        {
            TYPE_INFO(Component, &System::Object::Behaviour::s_typeInfo);

        public:
            explicit Component(Game::Object::GameObject& owner);
            ~Component() override;

            virtual void Update() {};
            virtual void LateUpdate() {};
            virtual void FixedUpdate() {};

            void Activation() final;
            void Deactivation() final;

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

        protected:
            const my::observer_ptr<Game::Object::GameObject> m_owner;

        protected:
            void OnDestroy() override;

        private:
            bool m_activeInHierarchy;
        };
    }  // namespace Component
}  // namespace Game
