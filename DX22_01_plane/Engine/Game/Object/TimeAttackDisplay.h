#pragma once

#include <string>

#include "GameObject.h"

namespace Game
{
    namespace Object
    {
        class StageManager;

        /// <summary>
        /// フリーランの開始合図とタイムアタックの走行HUDを表示する
        /// </summary>
        class TimeAttackDisplay : public GameObject
        {
            TYPE_INFO(TimeAttackDisplay, &GameObject::s_typeInfo);

        public:
            static constexpr float GO_SECONDS = 0.8f;

        public:
            // フリーランは開始合図だけを表示する。
            using GameObject::GameObject;
            TimeAttackDisplay(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene, std::string stageLabel, const StageManager& race);

            /// <summary>
            /// GOの表示開始から次のカウントダウンまでtrueを返す。
            /// </summary>
            bool IsStarted() const
            {
                return m_isStarted;
            }

        public:
            // --- セッター ---

            // シーンの操作解禁と同じ残り時間を使用する。0秒以降はGOの表示区間。
            void SetCountdown(float remaining)
            {
                m_countdown = remaining;
                m_isStarted = remaining <= 0.0f;
            }

        protected:
            void OnAwake() override;
            void OnEnable() override;
            void OnDisable() override;

        private:
            std::string m_panelName;
            std::string m_stageLabel;
            my::observer_ptr<const StageManager> m_race;  // 同じシーンの走行中だけ参照する
            float m_countdown = 0.0f;
            bool m_isStarted = false;

            void Draw() const;
        };
    }  // namespace Object
}  // namespace Game
