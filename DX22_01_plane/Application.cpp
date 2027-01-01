//インクルード=================================================
#include "Application.h"

#include <algorithm>
#include <exception>

#include "AppConfig.h"
#include "DebugConfig.h"
#include "Engine/Common/FixedStep.h"
#include "Engine/Common/SingletonLocator.h"
#include "Engine/System/Debug/Logger.h"
#include "Engine/System/Debug/Primitive.h"
#include "Engine/System/Debug/Profiler.h"
#include "Engine/System/Render/Device.h"
#include "Engine/System/Render/Pipeline.h"
#include "Engine/System/Scene/Renderer.h"
#include "Engine/System/UI/Renderer.h"
#include "Engine/System/Window/Window.h"

// API
#include "Engine/API/AudioManagerAPI.h"
#include "Engine/API/InputManagerAPI.h"
#include "Engine/API/SceneManagerAPI.h"
#include "Engine/API/TimerAPI.h"

#pragma comment(lib, "WinMM.Lib")

/// <summary>
/// タイマー精度を設定
/// </summary>
Application::Application()
{
    m_timerPeriodSet = timeBeginPeriod(1) == TIMERR_NOERROR;
}

/// <summary>
/// タイマー精度を元に戻す
/// </summary>
Application::~Application()
{
    if (m_timerPeriodSet)
    {
        timeEndPeriod(1);
    }
}

/// <summary>
/// アプリケーションの実行
/// </summary>
/// <returns>アプリケーションの終了コード</returns>
int Application::Run(const AppConfig& config)
{
    if (s_current || m_state != State::Uninitialized)
    {
        return static_cast<int>(ExitCode::InvalidState);
    }

    s_current = this;
    m_state   = State::Initializing;

    try
    {
        const ExitCode result = Initialize(config);
        if (result != ExitCode::Success)
        {
            m_exitCode = static_cast<int>(result);
        }
        else if (m_state == State::Initializing)
        {
            m_state = State::Running;
            MainLoop(config);
        }
    }
    catch (const std::exception& e)
    {
        OutputDebugStringA(e.what());
        m_exitCode = static_cast<int>(ExitCode::UnexpectedError);
    }
    catch (...)
    {
        OutputDebugStringA("Unexpected application error.\n");
        m_exitCode = static_cast<int>(ExitCode::UnexpectedError);
    }

    Finalize();
    s_current = nullptr;

    return m_exitCode;
}

/// <summary>
/// 最初の終了要求を受け付け、処理中のフレームが完了してから終了する
/// </summary>
/// <param name="exitCode">終了コード</param>
void Application::RequestExit(int exitCode) noexcept
{
    if (!s_current || (s_current->m_state != State::Initializing && !s_current->IsRunning() && !s_current->IsSuspended()))
    {
        return;
    }

    s_current->m_exitCode = exitCode;
    s_current->m_state    = State::ExitRequested;
}

/// <summary>
/// アプリケーションの初期化
/// </summary>
/// <returns>初期化の結果を表す終了コード</returns>
Application::ExitCode Application::Initialize(const AppConfig& config)
{
    // 初期化の途中で失敗しても、そこまでに取得したリソースを解放できるようにする
    m_finalizers.push_back(System::Window::FinalizeWnd);
    if (!System::Window::InitializeWnd(config.windowTitle, config.width, config.height, config.iconResourceId, config.cursorResourceId))
    {
        return ExitCode::WindowInitializationFailed;
    }

    if (!InitializeSystems())
    {
        return ExitCode::GraphicsInitializationFailed;
    }

    // 描画側のリサイズ処理が登録されてから切り替える
    if (config.fullscreen)
    {
        System::Window::ToggleFullscreen(System::Window::GetWindow());
    }

    m_finalizers.push_back(Common::DisposeAllSingletons);
    if (!Common::AwakeAllSingletons())
    {
        return ExitCode::SystemInitializationFailed;
    }

    InitializeDebug();

    API::Timer().SetTargetFPS(config.targetFPS);
    API::Timer().SetFrameLimitEnabled(config.frameLimitEnabled);
    System::Render::SetVSyncEnabled(config.vSyncEnabled);

    m_accumulator = 0.0f;

    m_initialSceneLoad = API::Scene().LoadScene(config.initialScene, {config.transitionScene});
    if (m_initialSceneLoad.Get() == System::Scene::SceneLoadStatus::Failed)
    {
        return ExitCode::SceneInitializationFailed;
    }

    return ExitCode::Success;
}

/// <summary>
/// 描画システムの初期化
/// </summary>
/// <returns>初期化に成功したかどうか</returns>
bool Application::InitializeSystems()
{
    m_finalizers.push_back(System::Render::ShutdownDirectX);
    if (!System::Render::BootDirectX())
    {
        System::Debug::Logger::ErrorToMessageBox("Failed to initialize DirectX.");
        return false;
    }

    m_finalizers.push_back(System::Render::FinalizePipeline);
    if (!System::Render::InitializePipeline())
    {
        System::Debug::Logger::ErrorToMessageBox("Failed to initialize render pipeline.");
        return false;
    }

    m_finalizers.push_back(System::UI::Shutdown);
    if (!System::UI::Initialize(System::Window::GetWindow(), System::Render::GetDevice(), System::Render::GetDeviceContext()))
    {
        System::Debug::Logger::ErrorToMessageBox("Failed to initialize ImGui.");
        return false;
    }

    return true;
}

/// <summary>
/// デバッグ機能の初期化
/// </summary>
void Application::InitializeDebug()
{
    m_finalizers.push_back(System::Debug::Primitive::Uninit);
    System::Debug::Primitive::Init();

    m_finalizers.push_back(System::Debug::Logger::ShutdownAndSaveLog);
    System::Debug::Logger::StartCommandLineListener();

    RegisterDebugItems();

#if defined(ENABLE_PROFILER)
    m_finalizers.push_back(System::Debug::Profiler::Shutdown);
    System::Debug::Profiler::Initialize();
#endif
}

/// <summary>
/// 初期化の逆順に終了処理を実行する
/// </summary>
void Application::Finalize() noexcept
{
    m_state            = State::ShuttingDown;
    m_initialSceneLoad = {};

    for (auto it = m_finalizers.rbegin(); it != m_finalizers.rend(); ++it)
    {
        try
        {
            (*it)();
        }
        catch (...)
        {
            // 残りの終了処理も実行し、先に発生したエラーは保持する
            OutputDebugStringA("Application cleanup failed.\n");
            if (m_exitCode == static_cast<int>(ExitCode::Success))
            {
                m_exitCode = static_cast<int>(ExitCode::UnexpectedError);
            }
        }
    }

    m_finalizers.clear();
    m_state = State::Terminated;
}

/// <summary>
/// メインループの実行
/// </summary>
void Application::MainLoop(const AppConfig& config)
{
    while (ProcessMessages())
    {
        UpdateWindowState(config);
        if (IsSuspended())
        {
            WaitForEvents();
            continue;
        }

        BeginFrame();

        Update();
        Render();

        EndFrame();

        if (m_initialSceneLoad.pStatus)
        {
            CheckInitialSceneLoad();
        }
    }
}

/// <summary>
/// Windowsメッセージの処理
/// </summary>
/// <returns>メインループを継続する場合はtrue</returns>
bool Application::ProcessMessages()
{
    MSG msg = {};

    while ((IsRunning() || IsSuspended()) && PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
    {
        if (msg.message == WM_QUIT)
        {
            RequestExit(static_cast<int>(msg.wParam));
            return false;
        }

        // ゲーム画面から切り離したImGuiパネルの操作も入力デバイスの判定に含める
        if (msg.hwnd == System::Window::GetWindow() || System::UI::IsViewportWindow(msg.hwnd))
        {
            API::Input().ProcessMessage(msg);
        }

        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return IsRunning() || IsSuspended();
}

/// <summary>
/// 停止中は復帰や終了のメッセージが届くまで待機する
/// </summary>
void Application::WaitForEvents()
{
    // 状態の確認中に届いたメッセージも待機の対象にする
    if (MsgWaitForMultipleObjectsEx(0, nullptr, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE) == WAIT_FAILED)
    {
        RequestExit(static_cast<int>(ExitCode::UnexpectedError));
    }
}

/// <summary>
/// 非同期で読み込む初期シーンの反映が完了するまで、ロードの失敗を監視する
/// </summary>
void Application::CheckInitialSceneLoad()
{
    const auto status = m_initialSceneLoad.Get();
    if (status == System::Scene::SceneLoadStatus::Failed)
    {
        RequestExit(static_cast<int>(ExitCode::SceneInitializationFailed));
    }
    else if (status == System::Scene::SceneLoadStatus::Applied)
    {
        m_initialSceneLoad = {};
    }
}

/// <summary>
/// ウィンドウの状態に応じて停止・復帰とFPS制限を切り替える
/// </summary>
void Application::UpdateWindowState(const AppConfig& config)
{
    const HWND window     = System::Window::GetWindow();
    const HWND foreground = GetForegroundWindow();

    // 切り離したImGuiパネルの操作中もアクティブとして扱う
    const bool minimized = IsIconic(window) != FALSE;
    const bool active    = !minimized && (foreground == window || System::UI::IsViewportWindow(foreground));

    if ((minimized && config.suspendWhenMinimized) || (!active && config.pauseWhenInactive))
    {
        if (IsRunning())
        {
            Suspend();
        }
        return;
    }

    if (IsSuspended())
    {
        Resume();
    }

    API::Timer().SetBackgroundFrameLimit(active ? 0.0f : config.backgroundFPS);
}

/// <summary>
/// ゲームの更新と描画を一時停止する
/// </summary>
void Application::Suspend()
{
    m_state = State::Suspended;
    API::Timer().Suspend();
    API::Audio().Suspend();
    API::Input().SetVibration(0, 0.0f);
}

/// <summary>
/// 停止前の固定更新の残り時間を持ち越さずに再開する
/// </summary>
void Application::Resume()
{
    m_accumulator = 0.0f;
    System::UI::ResetFrameTime();
    API::Audio().Resume();
    m_state = State::Running;
}

/// <summary>
/// 1フレームの開始処理
/// </summary>
void Application::BeginFrame()
{
    API::Timer().BeginFrame();
}

/// <summary>
/// 1フレームの更新
/// </summary>
void Application::Update()
{
    PROFILE_CPU(Update);

    auto& input = API::Input();
    input.Update();

    // カーソルの表示とImGuiのマウス入力を同じ条件で切り替える
    const bool isMouseInput = input.GetLastInputDevice() == System::Input::InputDevice::Mouse;
    System::Window::SetCursorVisible(isMouseInput);
    System::UI::SetMouseInputEnabled(isMouseInput);

    const auto& timer = API::Timer();
    API::Audio().Update(timer.GetDeltaTime());

    // バックグラウンドでの待機の遅れが蓄積し、復帰後に固定更新が集中するのを防ぐ
    constexpr float FIXED_DELTA_TIME = Utility::Timer::FIXED_DELTA_TIME;
    float deltaTime                  = timer.GetDeltaTime();
    if (timer.IsBackgroundFrameLimitEnabled())
    {
        deltaTime = (std::min)(deltaTime, FIXED_DELTA_TIME * MAX_FIXED_UPDATE_STEPS);
    }

    const int fixedUpdateCount = Common::CalculateFixedUpdateCount(deltaTime, FIXED_DELTA_TIME, MAX_FIXED_UPDATE_STEPS, m_accumulator);
    API::Scene().Update(fixedUpdateCount);
}

/// <summary>
/// 1フレームの描画
/// </summary>
void Application::Render()
{
    {
        PROFILE_CPU(Render);
#if defined(ENABLE_PROFILER)
        System::Debug::Profiler::BeginScene();
#endif
        System::Render::Begin();
        System::Scene::Render();
#if defined(ENABLE_PROFILER)
        System::Debug::Profiler::EndScene();
#endif
    }
    {
        PROFILE_CPU(UI);
        System::UI::Render();
    }
    PROFILE_CPU(Present);
    System::Render::End();
}

/// <summary>
/// 1フレームの終了処理
/// </summary>
void Application::EndFrame()
{
    PROFILE_CPU(Wait);
    if (!API::Timer().IsFrameLimitEnabled())
    {
        System::Render::LimitFrameQueue();
    }
    API::Timer().EndFrame();
}
