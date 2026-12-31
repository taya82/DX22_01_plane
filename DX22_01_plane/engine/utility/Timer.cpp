//インクルード=================================================
#include "Timer.h"

#include <algorithm>
#include <cmath>
#include <immintrin.h>
#include <thread>

#include "Engine/System/Debug/Profiler.h"

namespace Utility
{
    /// <summary>
    /// メンバ変数の初期化
    /// </summary>
    Timer::Timer() :
        m_frameStart(Clock::now()),
        m_deltaTime(0.0f),
        m_totalTime(0.0)
    {
        SetTargetFPS(60.0f);
    }

    /// <summary>
    /// ゲームタイマーの初期化
    /// </summary>
    void Timer::OnAwake()
    {
        if (!m_waitableTimer)
        {
            m_waitableTimer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_MODIFY_STATE | SYNCHRONIZE);
        }
        m_frameStart = Clock::now();
    }

    /// <summary>
    /// 待機用タイマーの解放
    /// </summary>
    void Timer::OnDispose()
    {
        if (m_waitableTimer)
        {
            CloseHandle(m_waitableTimer);
            m_waitableTimer = nullptr;
        }
    }

    /// <summary>
    /// 目標FPSからフレーム開始間隔を設定する
    /// </summary>
    /// <param name="fps">目標FPS</param>
    void Timer::SetTargetFPS(float fps)
    {
        if (!std::isfinite(fps))
        {
            return;
        }
        m_targetFps = std::max(fps, 1.0f);
        UpdateFrameTime();
    }

    /// <summary>
    /// 通常時のFPS設定を保持したまま、非アクティブ時の上限を切り替える
    /// </summary>
    /// <param name="fps">FPSの上限。0以下で解除する</param>
    void Timer::SetBackgroundFrameLimit(float fps)
    {
        if (fps == m_backgroundFps)
        {
            return;
        }

        m_backgroundFps = std::isfinite(fps) && fps > 0.0f ? std::max(fps, 1.0f) : 0.0f;
        UpdateFrameTime();
    }

    /// <summary>
    /// 有効なFPS制限のうち、低い方に合わせてフレーム間隔を更新する
    /// </summary>
    void Timer::UpdateFrameTime()
    {
        m_effectiveFps = m_targetFps;
        if (IsBackgroundFrameLimitEnabled() && (!m_frameLimitEnabled || m_backgroundFps < m_targetFps))
        {
            m_effectiveFps = m_backgroundFps;
        }
        m_frameTime = std::chrono::ceil<Clock::duration>(std::chrono::duration<double>(1.0 / m_effectiveFps));
    }

    /// <summary>
    /// 計測を一時停止し、次のフレーム開始時に再開する
    /// </summary>
    void Timer::Suspend()
    {
        m_suspendedAt = Clock::now();
        m_deltaTime   = 0.0f;
    }

    /// <summary>
    /// デルタタイム・トータルタイムの計算
    /// </summary>
    void Timer::BeginFrame()
    {
        const auto currentTime = Clock::now();
        const auto elapsed     = m_suspendedAt.value_or(currentTime) - m_frameStart;
        m_frameStart           = currentTime;
#if defined(ENABLE_PROFILER)
        // 直前のフレームの計測には一時停止中の時間を含めない
        System::Debug::Profiler::BeginFrame(std::chrono::duration<double, std::milli>(elapsed).count(), m_effectiveFps);
#endif

        // 復帰したフレームはデルタタイムを0とし、累計時間は維持する
        const float elapsedSec = m_suspendedAt ? 0.0f : std::chrono::duration<float>(elapsed).count();
        m_suspendedAt.reset();

        constexpr float MAX_DELTA_TIME = 0.05f;
        m_deltaTime                    = std::min(elapsedSec, MAX_DELTA_TIME);
        m_totalTime += static_cast<double>(m_deltaTime);
    }

    /// <summary>
    /// 目標フレーム時間に達するまで待機する
    /// </summary>
    void Timer::EndFrame()
    {
        // 上限を外しても、固定更新の間隔とプロファイラーの目標時間は維持する。
        PROFILE_COUNT(frameLimitEnabled = IsFrameLimitEnabled());
        if (!IsFrameLimitEnabled())
        {
            return;
        }

        // Presentを含めて目標時間を超えた場合は、そのまま次のフレームに進む。
        const auto deadline  = m_frameStart + m_frameTime;
        const auto remaining = deadline - Clock::now();
        if (remaining <= Clock::duration::zero())
        {
            return;
        }

        // 非アクティブ時はスピン待機を行わず、CPU負荷を抑える
        if (IsBackgroundFrameLimitEnabled())
        {
            std::this_thread::sleep_until(deadline);
            return;
        }

        // 起床の遅れを見込んで少し早めに待機を解除し、最後の短い区間だけスピンする。
        constexpr auto SPIN_MARGIN = std::chrono::microseconds(650);
        if (remaining > SPIN_MARGIN)
        {
            // Windowsの相対時刻は100 ns単位の負数で指定する。
            using TimerTick = std::chrono::duration<LONGLONG, std::ratio<1, 10000000>>;
            LARGE_INTEGER dueTime {};
            dueTime.QuadPart = -std::chrono::ceil<TimerTick>(remaining - SPIN_MARGIN).count();
            if (!m_waitableTimer || !SetWaitableTimer(m_waitableTimer, &dueTime, 0, nullptr, nullptr, FALSE)
                || WaitForSingleObject(m_waitableTimer, INFINITE) != WAIT_OBJECT_0)
            {
                // 高精度タイマーを使えない環境では従来のスリープで待機する。
                std::this_thread::sleep_until(deadline - std::chrono::milliseconds(1));
            }
        }

        while (Clock::now() < deadline)
        {
            _mm_pause();
        }
    }
}  // namespace Utility
