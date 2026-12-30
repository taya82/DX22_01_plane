//インクルード=================================================
#include "Application.h"

#include "Engine/Game/Game.h"
#include "Engine/System/Window/Window.h"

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
    // 初期化に成功したらゲームループを実行する
    if (const bool result = InitializeApp(width, height); result == true)
    {
        Game::Execute();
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
