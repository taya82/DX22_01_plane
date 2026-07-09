#pragma once

#include <random>

namespace Utility
{
    /// <summary>
    /// 乱数に関するクラス
    /// </summary>
    class RandomGenerator
    {
    private:
        // スレッドごとの乱数エンジンを取得する関数
        static std::mt19937& engine();

    public:
        RandomGenerator() = delete;

        [[nodiscard]] static int RandomInt(int min, int max);           // 整数の一様乱数（min〜max）
        [[nodiscard]] static float RandomFloat(float min, float max);   // 浮動小数の一様乱数（min〜max）
        [[nodiscard]] static bool CheckProbability(float probability);  // 指定確率（0.0〜1.0）で true を返す
    };
}  // namespace Utility