#pragma once

#include <vector>

#include "Engine/System/Scene/SceneLoadHandle.h"

struct AppConfig;

/// <summary>
/// アプリケーションの起動、メインループ、終了処理を管理するクラス
/// </summary>
class Application
{
public:
    /// <summary>
    /// アプリケーションの実行状態
    /// </summary>
    enum class State
    {
        Uninitialized,
        Initializing,
        Running,
        Suspended,
        ExitRequested,
        ShuttingDown,
        Terminated,
    };

    /// <summary>
    /// アプリケーションの終了コード
    /// </summary>
    enum class ExitCode
    {
        Success                      = 0,
        WindowInitializationFailed   = 1,
        GraphicsInitializationFailed = 2,
        SystemInitializationFailed   = 3,
        SceneInitializationFailed    = 4,
        UnexpectedError              = 5,
        InvalidState                 = 6,
    };

public:
    Application();
    ~Application();

    Application(const Application&)            = delete;
    Application& operator=(const Application&) = delete;

    [[nodiscard]] int Run(const AppConfig& config);

    // メインスレッドから終了を要求する。終了確認は呼び出し側で行う。
    static void RequestExit(int exitCode = 0) noexcept;

public:
    // --- ゲッター ---

    [[nodiscard]] State GetState() const
    {
        return m_state;
    }

    [[nodiscard]] bool IsRunning() const
    {
        return m_state == State::Running;
    }

    [[nodiscard]] bool IsSuspended() const
    {
        return m_state == State::Suspended;
    }

private:
    // --- 初期化・終了処理 ---

    [[nodiscard]] ExitCode Initialize(const AppConfig& config);
    [[nodiscard]] bool InitializeSystems();
    void InitializeDebug();
    void Finalize() noexcept;

    // --- メインループ ---

    void MainLoop(const AppConfig& config);
    [[nodiscard]] bool ProcessMessages();
    static void WaitForEvents();
    void CheckInitialSceneLoad();

    // --- ウィンドウの状態管理 ---

    void UpdateWindowState(const AppConfig& config);
    void Suspend();
    void Resume();

    // --- フレーム処理 ---

    static void BeginFrame();
    void Update();
    static void Render();
    static void EndFrame();

private:
    using Finalizer = void (*)();

    static constexpr int MAX_FIXED_UPDATE_STEPS = 4;  // 120 Hzで約33 ms分まで固定更新する

    static inline Application* s_current = nullptr;  // Run中のみ有効

private:
    State m_state         = State::Uninitialized;
    int m_exitCode        = static_cast<int>(ExitCode::Success);
    bool m_timerPeriodSet = false;

    std::vector<Finalizer> m_finalizers;  // 初期化の逆順に呼び出す終了処理
    System::Scene::SceneLoadHandle m_initialSceneLoad;

    float m_accumulator = 0.0f;  // 固定更新のための累積時間
};
