//インクルード=================================================
#include "RandomGenerator.h"

#include <chrono>

namespace Utility
{
    /// <summary>
    /// min～max の範囲で一つの整数を返す
    /// </summary>
    /// <param name="min">最小値</param>
    /// <param name="max">最大値</param>
    /// <returns>min～max の範囲で生成された乱数</returns>
    int RandomGenerator::GetRandomInt(int min, int max)
    {
        std::uniform_int_distribution<int> dist(min, max);
        return dist(GetEngine());
    }

    /// <summary>
    /// min～max の範囲で一つの浮動小数を返す
    /// </summary>
    /// <param name="min">最小値</param>
    /// <param name="max">最大値</param>
    /// <returns>min～max の範囲で生成された乱数</returns>
    float RandomGenerator::GetRandomFloat(float min, float max)
    {
        std::uniform_real_distribution<float> dist(min, max);
        return dist(GetEngine());
    }

    /// <summary>
    /// 指定確率でtrueを返す
    /// </summary>
    /// <param name="probability">true を返す確率（0.0～1.0）</param>
    /// <returns>指定確率で true を返す</returns>
    bool RandomGenerator::CheckProbability(float probability)
    {
        std::bernoulli_distribution dist(probability);
        return dist(GetEngine());
    }

    /// <summary>
    /// スレッド固有の乱数エンジンを取得（初期化）する内部関数
    /// </summary>
    /// <returns>乱数エンジンへの参照</returns>
    std::mt19937& RandomGenerator::GetEngine()
    {
        // thread_local: スレッドごとに1つだけ作られる静的変数
        // そのスレッドで「初めて」呼ばれた時だけ初期化コードが走る
        static thread_local std::mt19937 engine(
            []
            {
                std::random_device rd;

                // ハードウェア乱数と時刻を混合して、より強固なシード列を生成
                std::seed_seq seq {
                    (uint64_t)rd(),
                    (uint64_t)std::chrono::high_resolution_clock::now().time_since_epoch().count(),
                    (uint64_t)rd(),
                    reinterpret_cast<std::uintptr_t>(
                        &rd)  // この変数のメモリアドレスも混ぜる（スレッドごとに異なるため）
                };

                return std::mt19937(seq);
            }());

        return engine;
    }
}  // namespace Utility