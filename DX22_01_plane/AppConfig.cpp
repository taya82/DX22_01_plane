//インクルード=================================================
#include "AppConfig.h"

#include "Engine/Game/Scene/SceneTypes.h"
#include "Resource.h"

/// <summary>
/// アプリケーションの起動設定を取得する
/// </summary>
/// <returns>ウィンドウ、描画、バックグラウンド動作、シーンの設定</returns>
AppConfig GetAppConfig()
{
    return {
        // ウィンドウ設定
        .windowTitle      = L"DAMPER DRIVE",
        .width            = 1280,
        .height           = 720,
        .fullscreen       = false,
        .iconResourceId   = IDI_DAMPER_DRIVE,
        .cursorResourceId = IDC_DAMPER_DRIVE,

        // 描画設定
        .targetFPS         = 120.0f,
        .frameLimitEnabled = true,
        .vSyncEnabled      = false,

        // バックグラウンド設定
        .backgroundFPS        = 30.0f,
        .pauseWhenInactive    = false,
        .suspendWhenMinimized = true,

        // シーン設定
        .initialScene    = Game::Scene::TITLE_SCENE,
        .transitionScene = Game::Scene::LOAD_SCENE,
    };
}
