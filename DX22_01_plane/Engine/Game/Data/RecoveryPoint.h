#pragma once

#include "Engine/Common/Math/MathTypes.h"

namespace Game
{
    namespace Data
    {
        /// <summary>
        /// 車体の傾きを持ち越さずに走行を再開する位置と向き
        /// </summary>
        struct RecoveryPoint
        {
            Common::Math::Vector3 position;
            float yaw;  // +Z方向を0度とする
        };
    }  // namespace Data
}  // namespace Game
