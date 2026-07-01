//インクルード=================================================
#include "FixedStep.h"

namespace Common
{
    /// <summary>
    /// 固定更新の回数を計算する
    /// </summary>
    /// <param name="deltaTime">前フレームからの経過時間</param>
    /// <param name="fixedDeltaTime">固定更新の間隔</param>
    /// <param name="maxSteps">最大固定更新回数</param>
    /// <param name="accumulator">経過時間の蓄積値</param>
    /// <returns>実行する固定更新の回数</returns>
    int CalculateFixedUpdateCount(float deltaTime, float fixedDeltaTime, int maxSteps, float& accumulator)
    {
        if (fixedDeltaTime <= 0.0f || maxSteps <= 0)
        {
            return 0;
        }

        accumulator += deltaTime;

        int steps = 0;
        while (accumulator >= fixedDeltaTime && steps < maxSteps)
        {
            accumulator -= fixedDeltaTime;
            ++steps;
        }

        return steps;
    }
}  // namespace Common