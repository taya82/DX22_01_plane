#pragma once

#include <string>

#include "GameObject.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// 停止中のゲーム画面に重ねるポーズメニュー
        /// </summary>
        class PausePanel : public GameObject
        {
            TYPE_INFO(PausePanel, &GameObject::s_typeInfo);

        public:
            /// <summary>
            /// ポーズメニューで選択できるアクション
            /// </summary>
            enum class Action
            {
                None,
                Close,
                Retry,
                Title
            };

        public:
            using GameObject::GameObject;

            [[nodiscard]] Action ConsumeAction();

        protected:
            void OnAwake() override;
            void OnEnable() override;
            void OnDisable() override;

        private:
            std::string m_panelName;
            Action m_action     = Action::None;
            int m_selectedIndex = 0;

        private:
            void DrawImGui();
        };
    }  // namespace Object
}  // namespace Game
