#pragma once

#include <cmath>

#include "Engine/Common/Math/MathTypes.h"

namespace Game
{
    namespace Math
    {
        /// <summary>
        /// 周波数の異なる波を重ね、上下を中心にした発進時の細かな揺れを求める。
        /// </summary>
        /// <param name="elapsed">揺れ始めてからの経過時間 [秒]</param>
        /// <param name="amplitude">上下方向の最大振幅</param>
        /// <returns>指定した振幅と同じ単位での右方向と上方向の変位</returns>
        [[nodiscard]] inline Common::Math::Vector2 CalculateLaunchShake(float elapsed, float amplitude)
        {
            const float phase = DirectX::XM_2PI * elapsed;
            const float right = 0.20f * std::sin(6.5f * phase) + 0.10f * std::sin(11.0f * phase);
            const float up    = 0.60f * std::sin(9.0f * phase) + 0.25f * std::sin(13.5f * phase) + 0.15f * std::sin(5.5f * phase);
            return {right * amplitude, up * amplitude};
        }
    }  // namespace Math
}  // namespace Game
