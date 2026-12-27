#pragma once

#include <string>

#include "GameObject.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// タイムアタック用のプリセットを確認してフリーランからステージ選択へ戻るUI
        /// </summary>
        class FreeRunReturnPanel : public GameObject
        {
            TYPE_INFO(FreeRunReturnPanel, &GameObject::s_typeInfo);

        public:
            using GameObject::GameObject;

        protected:
            void OnAwake() override;
            void OnEnable() override;
            void OnDisable() override;

        private:
            std::string m_panelName;
            std::string m_presetName;
            bool m_blockedGameplayInput = false;
            bool m_cancelFocused        = false;
            bool m_fading               = false;

        private:
            void DrawImGui();
            void DrawConfirmation(float uiScale);
            void ReleaseGameplayInput();
        };
    }  // namespace Object
}  // namespace Game
