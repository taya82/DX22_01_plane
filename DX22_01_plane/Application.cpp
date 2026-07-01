//インクルード=================================================
#include "Application.h"

#include "game/core/Game.h"
#include "system/Window.h"

/// <summary>
/// タイマー精度を設定
/// </summary>
Application::Application()
{
    timeBeginPeriod(1);
}

/// <summary>
/// タイマー精度を元に戻す
/// </summary>
Application::~Application()
{
    timeEndPeriod(1);
}

/// <summary>
/// アプリケーションの実行
/// </summary>
void Application::Run(uint32_t width, uint32_t height)
{
    // 初期化に成功したらメインループを実行する
    if (const bool result = InitializeApp(width, height); result == true)
    {
        MainLoop();
    }

    FinalizeApp();  // 終了処理
}

/// <summary>
/// アプリケーションの初期化を行う内部関数
/// </summary>
/// <returns>初期化に成功したかどうか</returns>
bool Application::InitializeApp(uint32_t width, uint32_t height)
{
    return System::Window::InitializeWnd(width, height);
}

/// <summary>
/// アプリケーションの終了処理を行う内部関数
/// </summary>
void Application::FinalizeApp()
{
    System::Window::FinalizeWnd();
}

/// <summary>
/// アプリケーションのメインループを実行する内部関数
/// </summary>
void Application::MainLoop()
{
    using Game = Game::Core::Game;

    MSG msg = {};

    if (const bool result = Game::InitializeSystems(); result == false)
    {
        return;
    }

    // ゲームループ
    while (1)
    {
        // 新たにメッセージがあれば
        if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
            {
                break;
            }

            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        else
        {
            Game::MainLoop();
        }
    }

    Game::FinalizeSystems();
}