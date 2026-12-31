#pragma once

#include <cmath>

namespace Game
{
    namespace Math
    {
        /// <summary>
        /// 臨界減衰によって、値とその変化速度を滑らかに更新する
        /// </summary>
        /// <param name="target">追従先の目標値</param>
        /// <param name="response">追従の応答係数（正の値。大きいほど素早く追従する）</param>
        /// <param name="dt">前フレームからの経過時間（秒、0以上）</param>
        /// <param name="value">現在の値。更新後の値が格納される</param>
        /// <param name="velocity">現在の変化速度（値／秒）。更新後の速度が格納され、次回の計算に引き継ぐ</param>
        inline void SmoothFollow(float target, float response, float dt, float& value, float& velocity)
        {
            const float offset = value - target;
            const float step   = (velocity + response * offset) * dt;
            const float decay  = std::exp(-response * dt);
            value              = target + (offset + step) * decay;
            velocity           = (velocity - response * step) * decay;
        }
    }  // namespace Math
}  // namespace Game
