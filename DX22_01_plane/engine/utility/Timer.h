#pragma once

#include <Windows.h>

#include <chrono>
#include <optional>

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
        void Suspend();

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
            return m_frameLimitEnabled || IsBackgroundFrameLimitEnabled();
        }

        [[nodiscard]] bool IsBackgroundFrameLimitEnabled() const
        {
            return m_backgroundFps > 0.0f;
        }

        // --- セッター ---

        void SetTargetFPS(float fps);
        void SetBackgroundFrameLimit(float fps);

        void SetFrameLimitEnabled(bool enabled)
        {
            m_frameLimitEnabled = enabled;
            UpdateFrameTime();
        }

    private:
        using Clock = std::chrono::steady_clock;

        Clock::time_point m_frameStart;  // 現在のフレームの開始時刻
        Clock::duration m_frameTime;     // 目標フレーム時間
        std::optional<Clock::time_point> m_suspendedAt;
        HANDLE m_waitableTimer = nullptr;

        float m_deltaTime;   // デルタタイム
        double m_totalTime;  // 合計時間

        float m_targetFps;             // 通常時の目標FPS
        float m_backgroundFps = 0.0f;  // 非アクティブ時の上限（0で解除）
        float m_effectiveFps;          // 現在の目標FPS
        bool m_frameLimitEnabled = true;

    private:
        Timer();
        ~Timer() = default;

        void UpdateFrameTime();
    };
}  // namespace Utility
