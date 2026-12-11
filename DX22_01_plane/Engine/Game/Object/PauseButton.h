#pragma once

#include <string>

#include "GameObject.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// タイムアタックの走行中にポーズを開くボタン
        /// </summary>
        class PauseButton : public GameObject
        {
            TYPE_INFO(PauseButton, &GameObject::s_typeInfo);

        public:
            using GameObject::GameObject;

        protected:
            void OnAwake() override;
            void OnEnable() override;
            void OnDisable() override;

        private:
            std::string m_panelName;

        private:
            void DrawImGui();
        };
    }  // namespace Object
}  // namespace Game
