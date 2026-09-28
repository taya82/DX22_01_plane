#pragma once

#include <algorithm>
#include <chrono>
#include <shared_mutex>

#include "engine/common/Singleton.h"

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

        void BeginFrame();
        void EndFrame();

    public:
        // --- ゲッター ---

        [[nodiscard]] float GetDeltaTime() const
        {
            std::shared_lock<std::shared_mutex> lock(m_mtx);
            return m_deltaTime;
        }

        [[nodiscard]] double GetTotalTime() const
        {
            std::shared_lock<std::shared_mutex> lock(m_mtx);
            return m_totalTime;
        }

        // --- セッター ---

        void SetTargetFPS(float fps)
        {
            std::unique_lock<std::shared_mutex> lock(m_mtx);
            m_targetFps = std::max(fps, 1.0f);
            m_frameTime = 1.0f / m_targetFps;
        }

    private:
        std::chrono::high_resolution_clock::time_point m_previousTime;  // 前フレームの時間

        float m_deltaTime;   //デルタタイム
        double m_totalTime;  // 合計時間

        float m_targetFps;  // ターゲットfps
        float m_frameTime;  // 1フレームあたりの時間

        float m_minFps;
        float m_maxFps;

        mutable std::shared_mutex m_mtx;

    private:
        Timer();
        ~Timer() = default;

#ifdef _DEBUG
        void DebugFPS();
#endif
    };
}  // namespace Utility