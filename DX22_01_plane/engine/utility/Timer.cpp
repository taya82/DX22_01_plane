//インクルード=================================================
#include "Timer.h"

#include <immintrin.h>
#include <limits>
#include <thread>

#include "engine/system/debug/DebugUI.h"
#include "engine/utility/imgui/imgui.h"

using Clock = std::chrono::high_resolution_clock;

namespace Utility
{
    /// <summary>
    /// メンバ変数の初期化
    /// </summary>
    Timer::Timer() :
        m_deltaTime(0.0f),
        m_totalTime(0.0),
        m_targetFps(60.0f),
        m_frameTime(1.0f / m_targetFps),
        m_minFps(std::numeric_limits<float>::max()),
        m_maxFps(0.0f),
        m_previousTime(Clock::now())
    {}

    /// <summary>
    /// ゲームタイマーの初期化
    /// </summary>
    void Timer::OnAwake()
    {
        m_previousTime = Clock::now();

#ifdef _DEBUG
        System::Debug::DebugUI::RegisterDebugFunction("FPS Monitoring",
                                                      [this]()
                                                      {
                                                          DebugFPS();
                                                      });
#endif
    }

    /// <summary>
    /// デルタタイム・トータルタイムの計算
    /// </summary>
    void Timer::BeginFrame()
    {
        std::unique_lock<std::shared_mutex> lock(m_mtx);

        auto currentTime = Clock::now();

        std::chrono::duration<float> elapsed = currentTime - m_previousTime;
        float elapsedSec                     = elapsed.count();

        constexpr float MAX_DELTA_TIME = 0.05f;
        m_deltaTime                    = std::min(elapsedSec, MAX_DELTA_TIME);
        m_totalTime += static_cast<double>(m_deltaTime);
        m_previousTime = currentTime;

        // --- FPS最小・最大を更新 ---
        if (elapsedSec > 0.0f)
        {
            float fps = 1.0f / elapsedSec;
            m_minFps  = std::min(m_minFps, fps);
            m_maxFps  = std::max(m_maxFps, fps);
        }
    }

    /// <summary>
    /// 目標フレーム時間に達するまで待機する
    /// </summary>
    void Timer::EndFrame()
    {
        // フレーム開始時刻と目標フレーム時間をロック内で取得
        Clock::time_point frameEnd;
        {
            std::shared_lock<std::shared_mutex> lock(m_mtx);
            frameEnd =
                m_previousTime + std::chrono::duration_cast<Clock::duration>(std::chrono::duration<float>(m_frameTime));
        }
        float sleepSec = std::chrono::duration<float>(frameEnd - Clock::now()).count();

        // sleep_for はOS精度の都合で数ms遅れて起きることがある
        // そのため 1ms 手前で起こし、残りをビジーループで正確に待つ
        if (sleepSec > 0.002f)  // 2ms未満はsleepのオーバーヘッドが無駄なのでスキップ
        {
            std::this_thread::sleep_for(std::chrono::duration<float>(sleepSec - 0.001f));
        }

        // 指定時間が来るまで待機
        while (Clock::now() < frameEnd)
        {
            _mm_pause();
        }
    }

#ifdef _DEBUG
    /// <summary>
    /// デバッグ用のFPS表示関数
    /// </summary>
    void Timer::DebugFPS()
    {
        ImGui::Begin("FPS Monitoring");

        float dt  = deltaTime();
        float fps = (dt > 0.0f) ? (1.0f / dt) : 0.0f;

        ImGui::Text("DeltaTime : %.4f sec", dt);
        ImGui::Text("FPS       : %.1f", fps);

        {
            std::shared_lock<std::shared_mutex> lock(m_mtx);
            float displayMin = (m_minFps < std::numeric_limits<float>::max()) ? m_minFps : 0.0f;
            ImGui::Text("Min FPS   : %.1f", displayMin);
            ImGui::Text("Max FPS   : %.1f", m_maxFps);
        }

        if (ImGui::Button("Reset Min/Max"))
        {
            std::unique_lock<std::shared_mutex> lock(m_mtx);
            m_minFps = std::numeric_limits<float>::max();
            m_maxFps = 0.0f;
        }

        ImGui::End();
    }
#endif
}  // namespace Utility