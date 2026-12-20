#pragma once

#include <string>

#include "GameObject.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// ゴール演出にステージ名、確定タイム、操作案内を重ねて表示する
        /// </summary>
        class ResultUI : public GameObject
        {
            TYPE_INFO(ResultUI, &GameObject::s_typeInfo);

        public:
            ResultUI(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene, std::string stageLabel, double resultTime);

        protected:
            void OnAwake() override;
            void OnEnable() override;
            void OnDisable() override;

        private:
            std::string m_panelName;
            std::string m_stageLabel;
            double m_resultTime;

        private:
            void Draw() const;
        };
    }  // namespace Object
}  // namespace Game
