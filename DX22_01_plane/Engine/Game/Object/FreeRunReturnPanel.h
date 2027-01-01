#pragma once

#include <my/observer_ptr.h>
#include <string>

#include "GameObject.h"

namespace Game
{
    namespace Component
    {
        class CarAudio;
    }  // namespace Component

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

            void SetTarget(my::observer_ptr<Component::CarAudio> carAudio)
            {
                m_pCarAudio = carAudio;
            }

        protected:
            void OnAwake() override;
            void OnEnable() override;
            void OnDisable() override;

        private:
            my::observer_ptr<Component::CarAudio> m_pCarAudio;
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
