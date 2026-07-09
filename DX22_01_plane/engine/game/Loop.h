#pragma once

#include "engine/common/NonCopyable.h"

namespace Game
{
    /// <summary>
    /// ゲームループをまとめるクラス
    /// </summary>
    class Loop : private Common::NonCopyable
    {
    private:
        static inline constexpr int MAX_STEPS = 2;     // 最大固定更新回数
        static inline float s_accumulator     = 0.0f;  // 固定更新のための累積時間

    private:
        [[nodiscard]] static bool Initialize();
        static void Finalize();

        [[nodiscard]] static bool InitializeDirectX();
        static void FinalizeDirectX();

        static void InitializeDebug();
        static void FinalizeDebug();

        static void Update();
        static void Draw();

    public:
        Loop()  = delete;
        ~Loop() = delete;

        static void Execute();
    };
}  // namespace Game