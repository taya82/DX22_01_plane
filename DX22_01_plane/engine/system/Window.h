#pragma once

#include <Windows.h>
#include <d3d11.h>

#include <cstdint>
#include <shared_mutex>

#include "engine/common/NonCopyable.h"

namespace System
{
    /// <summary>
    /// ウィンドウクラス
    /// </summary>
    class Window : private Common::NonCopyable
    {
    public:
        Window() = delete;

        [[nodiscard]] static bool InitializeWnd(uint32_t width, uint32_t height);  //ウィンドウの初期化
        static void FinalizeWnd();                                                 //ウィンドウの終了処理

        // フルスクリーン切り替え
        static void ToggleFullscreen(HWND hWnd);

        static void ResizeWindow(uint32_t windowWidth, uint32_t windowHeight);

        /// <summary>
        /// フルスクリーンかどうかを取得する
        /// </summary>
        /// <returns>フルスクリーンかどうか</returns>
        [[nodiscard]] static bool IsFullscreen()
        {
            std::shared_lock lock(s_mtx);
            return s_isFullscreen;
        }

        //プロシージャ
        static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);

    public:
        // --- ゲッター ---

        [[nodiscard]] static uint32_t GetWidth()
        {
            std::shared_lock lock(s_mtx);
            return s_width;
        }

        [[nodiscard]] static uint32_t GetHeight()
        {
            std::shared_lock lock(s_mtx);
            return s_height;
        }

        [[nodiscard]] static HWND GetWindow()
        {
            std::shared_lock lock(s_mtx);
            return s_hWnd;
        }

        [[nodiscard]] static D3D11_VIEWPORT GetViewport()
        {
            std::shared_lock lock(s_mtx);
            return s_viewport;
        }

    private:
        static inline HINSTANCE s_hInst = nullptr;  // インスタンスハンドル
        static inline HWND s_hWnd       = nullptr;  // ウィンドウハンドル

        static inline uint32_t s_width  = 0;
        static inline uint32_t s_height = 0;

        static inline D3D11_VIEWPORT s_viewport {};  // ビューポート構造体

        // フルスクリーン制御用
        static inline bool s_isFullscreen        = false;                      // 現在フルスクリーンかどうか
        static inline WINDOWPLACEMENT s_wndPlace = {sizeof(WINDOWPLACEMENT)};  // ウィンドウモード時の位置保存用

        static inline std::shared_mutex s_mtx;

    private:
        static void CalulateViewport(uint32_t windowWidth, uint32_t windowHeight);
    };
}  // namespace System