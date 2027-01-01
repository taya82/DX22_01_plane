//インクルード=================================================
#include <Windows.h>

#include <crtdbg.h>
#include <exception>

#include "AppConfig.h"
#include "Application.h"
#include "DebugConfig.h"

/// <summary>
/// エントリーポイント
/// </summary>
int main()
{
#if defined(DEBUG) || defined(_DEBUG)
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);

    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif  //defined(DEBUG) || defined(_DEBUG)

    try
    {
        RegisterDebugItems();
    }
    catch (const std::exception& e)
    {
        OutputDebugStringA(e.what());
        return static_cast<int>(Application::ExitCode::UnexpectedError);
    }
    catch (...)
    {
        OutputDebugStringA("Failed to register debug items.\n");
        return static_cast<int>(Application::ExitCode::UnexpectedError);
    }

    // アプリケーションの実行
    Application app;
    return app.Run(GetAppConfig());
}
