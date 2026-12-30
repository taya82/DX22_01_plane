#pragma once

#include <Windows.h>

#include <chrono>

#include "Engine/Common/Singleton.h"

namespace Utility
{
    /// <summary>
    /// <para>タイマーに関するクラス</para>
    /// <para>デルタタイムの取得やFPSの設定ができる</para>
    /// </summary>
    class Timer : public Common::Singleton<Timer>
    {
        friend class Common::Singleton<Timer>;

    public:
        static constexpr float FIXED_DELTA_TIME = 1.0f / 120.0f;  // 120 Hz固定デルタタイム

    public:
        void OnAwake();
        void OnDispose();

        void BeginFrame();
        void EndFrame();

    public:
        // --- ゲッター ---

        [[nodiscard]] float GetDeltaTime() const
        {
            return m_deltaTime;
        }

        [[nodiscard]] double GetTotalTime() const
        {
            return m_totalTime;
        }

        [[nodiscard]] bool IsFrameLimitEnabled() const
        {
            return m_frameLimitEnabled;
        }

        // --- セッター ---

        void SetTargetFPS(float fps);

        void SetFrameLimitEnabled(bool enabled)
        {
            m_frameLimitEnabled = enabled;
        }

    private:
        using Clock = std::chrono::steady_clock;

        Clock::time_point m_frameStart;  // 現在のフレームの開始時刻
        Clock::duration m_frameTime;     // 目標フレーム時間
        HANDLE m_waitableTimer = nullptr;

        float m_deltaTime;   // デルタタイム
        double m_totalTime;  // 合計時間

        float m_targetFps;                // 目標FPS
        bool m_frameLimitEnabled = true;  // 目標FPSに合わせて待機するか

    private:
        Timer();
        ~Timer() = default;
    };
}  // namespace Utility
