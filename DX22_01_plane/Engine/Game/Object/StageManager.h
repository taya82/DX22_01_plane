#pragma once

#include <optional>
#include <vector>

#include "Engine/Common/Math/MathTypes.h"
#include "GameObject.h"

namespace Game
{
    namespace Object
    {
        class CheckPoint;
        class Goal;

        /// <summary>
        /// 1回の走行の通過順とタイムを管理する。車とゲートは所属シーンが所有する
        /// </summary>
        class StageManager : public GameObject
        {
            TYPE_INFO(StageManager, &GameObject::s_typeInfo);

        public:
            /// <summary>
            /// ステージの状態
            /// </summary>
            enum class State
            {
                Ready,
                Running,
                Finished
            };

        public:
            using GameObject::GameObject;

            StageManager(Core::Layer layer,
                         my::observer_ptr<Scene::GameScene> scene,
                         my::observer_ptr<Component::Transform> car,
                         std::vector<my::observer_ptr<CheckPoint>> checkPoints,
                         my::observer_ptr<Goal> goal);

            void FixedUpdate() override;

            void StartRace();
            void ResetCrossingOrigin();

        public:
            // --- ゲッター ---

            [[nodiscard]] State GetState() const
            {
                return m_state;
            }
            [[nodiscard]] double GetTime() const
            {
                return m_time;
            }
            [[nodiscard]] std::size_t GetPassedCount() const
            {
                return m_nextIndex;
            }
            [[nodiscard]] std::size_t GetCheckPointCount() const
            {
                return m_checkPoints.size();
            }
            [[nodiscard]] float GetLastPassEffectProgress() const;

        protected:
            void OnAwake() override;

        private:
            my::observer_ptr<Component::Transform> m_car;
            std::vector<my::observer_ptr<CheckPoint>> m_checkPoints;
            my::observer_ptr<Goal> m_goal;
            State m_state           = State::Ready;
            std::size_t m_nextIndex = 0;
            double m_time           = 0.0;
            std::optional<Common::Math::Vector3> m_previousPosition;

        private:
            [[nodiscard]] CheckPoint& GetGate(std::size_t index) const;
            [[nodiscard]] Common::Math::Vector3 GetCrossingPosition() const;
            void RefreshGates();
        };
    }  // namespace Object
}  // namespace Game
