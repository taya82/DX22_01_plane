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
        m_frameTime = std::chrono::ceil<Clock::duration>(std::chrono::duration<double>(1.0 / m_targetFps));
    }

    /// <summary>
    /// デルタタイム・トータルタイムの計算
    /// </summary>
    void Timer::BeginFrame()
    {
        const auto currentTime = Clock::now();
        const auto elapsed     = currentTime - m_frameStart;
        m_frameStart           = currentTime;
        const float elapsedSec = std::chrono::duration<float>(elapsed).count();
#if defined(ENABLE_PROFILER)
        // ゲーム用の上限を適用する前に、直前のフレームの実時間を記録する。
        System::Debug::Profiler::BeginFrame(std::chrono::duration<double, std::milli>(elapsed).count(), m_targetFps);
#endif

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
        PROFILE_COUNT(frameLimitEnabled = m_frameLimitEnabled);
        if (!m_frameLimitEnabled)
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
