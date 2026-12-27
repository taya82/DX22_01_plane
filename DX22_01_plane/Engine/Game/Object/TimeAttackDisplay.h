#pragma once

#include <string>

#include "UIObject.h"

namespace Game
{
    namespace Object
    {
        class StageManager;

        /// <summary>
        /// フリーランの開始合図とタイムアタックの走行HUDを表示する
        /// </summary>
        class TimeAttackDisplay : public UIObject
        {
            TYPE_INFO(TimeAttackDisplay, &UIObject::s_typeInfo);

        public:
            static constexpr float GO_SECONDS = 0.8f;

        public:
            // フリーランは開始合図だけを表示する。
            using UIObject::UIObject;
            TimeAttackDisplay(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene, std::string stageLabel, const StageManager& race);
            void LateUpdate() override;

            /// <summary>
            /// GOの表示開始から次のカウントダウンまでtrueを返す。
            /// </summary>
            bool IsStarted() const
            {
                return m_isStarted;
            }

        public:
            // --- セッター ---

            void SetTextures(std::shared_ptr<const Graphics::Assets::TextureAsset> countdown,
                             std::shared_ptr<const Graphics::Assets::TextureAsset> go,
                             std::shared_ptr<const Graphics::Assets::TextureAsset> finish = nullptr);

            // シーンの操作解禁と同じ残り時間を使用する。0秒以降はGOの表示区間。
            void SetCountdown(float remaining)
            {
                m_countdown = remaining;
                m_isStarted = remaining <= 0.0f;
            }

            void SetFinishProgress(float progress)
            {
                m_finishProgress = progress;
            }

        protected:
            void OnAwake() override;
            void OnEnable() override;
            void OnDisable() override;

        private:
            std::string m_panelName;
            std::string m_stageLabel;
            my::observer_ptr<const StageManager> m_race;  // 同じシーンの走行中だけ参照する
            my::observer_ptr<Component::SpriteRenderer> m_signalRenderer;
            std::shared_ptr<const Graphics::Assets::TextureAsset> m_countdownTexture;
            std::shared_ptr<const Graphics::Assets::TextureAsset> m_goTexture;
            std::shared_ptr<const Graphics::Assets::TextureAsset> m_finishTexture;
            float m_countdown        = 0.0f;
            int m_lastCountdownDigit = -1;  // 未表示は-1、GOは0
            float m_finishProgress   = 0.0f;
            bool m_isStarted         = false;

        private:
            void DrawRaceHUD() const;
        };
    }  // namespace Object
}  // namespace Game
