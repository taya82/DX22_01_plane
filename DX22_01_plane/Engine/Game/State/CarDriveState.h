#pragma once

namespace Game
{
    namespace State
    {
        // 入力方向と車体の前後速度から走行状態を決める。入力APIや物理エンジンには依存しない。
        class CarDriveState
        {
        public:
            enum class Input
            {
                None,
                Forward,
                Reverse,
            };

            // 車体の移動方向ではなく、現在の駆動・制動処理を表す。
            enum class State
            {
                Coasting,  // 無入力。停止中も含み、駆動も制動もしない。
                Forward,
                Reverse,
                Braking,
            };

        public:
            CarDriveState();

            void Update(Input input, float forwardSpeed);
            void Reset();

        public:
            // --- ゲッター ---

            [[nodiscard]] State GetState() const
            {
                return m_state;
            }

        private:
            State m_state;
        };
    }  // namespace State
}  // namespace Game
