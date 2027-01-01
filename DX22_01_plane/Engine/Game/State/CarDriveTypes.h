#pragma once

namespace Game
{
    namespace State
    {
        /// <summary>
        /// プレイヤーが指定した駆動方向
        /// </summary>
        enum class DriveInput
        {
            None,
            Forward,
            Reverse,
        };

        /// <summary>
        /// 入力方向と車体の前後速度から決まる駆動・制動状態
        /// </summary>
        enum class DriveState
        {
            Coasting,  // 無入力。停止中も含む。
            Forward,
            Reverse,
            Braking,
        };
    }  // namespace State
}  // namespace Game
