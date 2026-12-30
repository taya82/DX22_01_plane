//インクルード=================================================
#include "main.h"

#include "Application.h"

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

    //FreeConsole();

    // アプリケーション実行
    Application app;
    app.Run(SCREEN_WIDTH, SCREEN_HEIGHT);

    return 0;
}
