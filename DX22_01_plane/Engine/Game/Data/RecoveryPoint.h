#pragma once

#include <SimpleMath.h>

namespace Game
{
    namespace Data
    {
        /// <summary>
        /// 車体の傾きを持ち越さずに走行を再開する位置と向き
        /// </summary>
        struct RecoveryPoint
        {
            DirectX::SimpleMath::Vector3 position;
            float yaw;  // +Z方向を0度とする
        };
    }  // namespace Data
}  // namespace Game
