#pragma once

#include <my/observer_ptr.h>
#include <string>

#include "GameObject.h"

namespace Game
{
    namespace Component
    {
        class CarRecovery;
    }

    namespace Object
    {
        /// <summary>
        /// 横転時の自動復帰までの秒数と手動復帰の長押しゲージを表示する
        /// </summary>
        class RecoveryDisplay : public GameObject
        {
            TYPE_INFO(RecoveryDisplay, &GameObject::s_typeInfo);

        public:
            using GameObject::GameObject;

            void SetTarget(my::observer_ptr<Component::CarRecovery> recovery)
            {
                m_recovery = recovery;
            }

        protected:
            void OnAwake() override;
            void OnEnable() override;
            void OnDisable() override;

        private:
            my::observer_ptr<Component::CarRecovery> m_recovery;
            std::string m_panelName;

        private:
            void DrawImGui() const;
        };
    }  // namespace Object
}  // namespace Game
