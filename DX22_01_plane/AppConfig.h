#pragma once

#include <cstdint>
#include <string_view>

/// <summary>
/// アプリケーションの起動設定
/// </summary>
struct AppConfig
{
    // ウィンドウ設定
    std::wstring_view windowTitle;
    uint32_t width;
    uint32_t height;
    bool fullscreen;
    uint16_t iconResourceId;
    uint16_t cursorResourceId;

    // 描画設定
    float targetFPS;
    bool frameLimitEnabled;
    bool vSyncEnabled;

    // バックグラウンド設定
    float backgroundFPS;
    bool pauseWhenInactive;
    bool suspendWhenMinimized;

    // シーン設定
    std::string_view initialScene;
    std::string_view transitionScene;
};

/// <summary>
/// アプリケーションの起動設定を取得する
/// </summary>
[[nodiscard]] AppConfig GetAppConfig();
