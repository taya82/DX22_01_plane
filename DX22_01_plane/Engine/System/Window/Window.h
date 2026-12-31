#pragma once

#include <Windows.h>

#include <cstdint>
#include <functional>
#include <string_view>

namespace System
{
    namespace Window
    {
        using ResizeCallback = std::function<void(uint32_t, uint32_t)>;

        [[nodiscard]] bool InitializeWnd(std::wstring_view windowTitle,
                                         uint32_t width,
                                         uint32_t height,
                                         uint16_t iconResourceId   = 0,
                                         uint16_t cursorResourceId = 0);
        void FinalizeWnd();

        // フルスクリーン切り替え
        void ToggleFullscreen(HWND hWnd);

        void ResizeWindow(uint32_t windowWidth, uint32_t windowHeight);

        // フルスクリーンかどうかを取得する
        [[nodiscard]] bool IsFullscreen();

        // --- ゲッター ---

        [[nodiscard]] uint32_t GetWidth();

        [[nodiscard]] uint32_t GetHeight();

        [[nodiscard]] HWND GetWindow();

        // --- セッター ---

        void SetCursorVisible(bool visible);

        void SetResizeCallback(ResizeCallback callback);
    }  // namespace Window
}  // namespace System
