#pragma once

#include <memory>
#include <string>

#include "GameObject.h"

namespace Graphics::Assets
{
    class TextureAsset;
}

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// ゴール演出にステージ名、確定タイム、自己ベスト更新、操作案内を重ねて表示する
        /// </summary>
        class ResultUI : public GameObject
        {
            TYPE_INFO(ResultUI, &GameObject::s_typeInfo);

        public:
            ResultUI(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene, std::string stageLabel, double resultTime);

        public:
            // --- セッター ---

            void SetNewRecordTexture(std::shared_ptr<const Graphics::Assets::TextureAsset> texture);

        protected:
            void OnAwake() override;
            void OnEnable() override;
            void OnDisable() override;

        private:
            std::string m_panelName;
            std::string m_stageLabel;
            double m_resultTime;
            std::shared_ptr<const Graphics::Assets::TextureAsset> m_newRecordTexture;
            double m_newRecordStartTime = 0.0;

        private:
            [[nodiscard]] bool IsNewRecordVisible() const;
            void Draw() const;
        };
    }  // namespace Object
}  // namespace Game
