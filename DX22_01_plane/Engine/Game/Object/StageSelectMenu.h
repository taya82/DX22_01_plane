#pragma once

#include <array>
#include <functional>
#include <string>
#include <utility>

#include "Engine/Game/Data/BestTimeIO.h"
#include "Engine/System/Scene/SceneLoadHandle.h"
#include "UIObject.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// ステージ選択メニューを表示し、選択入力を処理する
        /// </summary>
        class StageSelectMenu : public UIObject
        {
            TYPE_INFO(StageSelectMenu, &UIObject::s_typeInfo);

        public:
            static constexpr int STAGE_COUNT = 4;

        public:
            /// <summary>
            /// ステージ選択メニューの表示画面
            /// </summary>
            enum class Screen
            {
                Title,
                Result
            };

            /// <summary>
            /// ステージ選択メニューの状態
            /// </summary>
            enum class State
            {
                Closed,
                Opening,
                Selecting,
                Closing,
                Loading
            };

        public:
            StageSelectMenu(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene, Screen screen = Screen::Title);

            void Update() override;
            void Open();

        public:
            // --- ゲッター ---

            [[nodiscard]] State GetState() const
            {
                return m_state;
            }

            // --- セッター ---

            void SetStageTexture(int index, std::shared_ptr<const Graphics::Assets::TextureAsset> texture);

            // タイトルではメニューが消えた後、リザルトではキャンセル入力時に呼ばれる。
            void SetOnCancel(std::function<void()> onCancel)
            {
                m_onCancel = std::move(onCancel);
            }

        protected:
            void OnAwake() override;
            void OnEnable() override;
            void OnDisable() override;

        private:
            System::Scene::SceneLoadHandle m_loadHandle;
            Screen m_screen;
            State m_state;
            float m_stateTime;
            int m_selectedStage;
            std::function<void()> m_onCancel;
            std::array<my::observer_ptr<Component::SpriteRenderer>, STAGE_COUNT> m_menuRenderers {};
            std::string m_panelName;
            Data::BestTimeIO::Records m_bestTimes;
            float m_menuAlpha = 0.0f;

        private:
            void UpdateMenuTransition(float deltaTime);
            void UpdateSelection();
            void SelectStage(int index);
            void SetMenuProgress(float progress);
            void SetMenuAlpha(float alpha);
            void DrawSelectionDetail() const;
        };
    }  // namespace Object
}  // namespace Game
