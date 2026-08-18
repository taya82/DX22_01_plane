//インクルード=================================================
#include "Window.h"

#include "engine/utility/imgui/imgui.h"
#include "render/RenderPipeline.h"

// ImGuiのWin32プロシージャハンドラ(マウス対応)
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

constexpr wchar_t ClassName[]                  = L"2026 framework 就職作品";  //ウィンドウクラス名
constexpr wchar_t WindowName[]                 = L"2026 framework 就職作品";  //ウィンドウ名
constexpr WORD DEFAULT_APPLICATION_RESOURCE_ID = 32512;                       //標準アイコン・矢印カーソルのID

namespace System
{
    bool Window::InitializeWnd(uint32_t width, uint32_t height)
    {
        // High-DPI対応
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

        // インスタンスハンドルを取得
        auto hInst = GetModuleHandleW(nullptr);
        if (hInst == nullptr)
        {
            return false;
        }

        // ウィンドウクラスの設定
        WNDCLASSEXW wc   = {};
        wc.cbSize        = sizeof(WNDCLASSEXW);
        wc.style         = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc   = System::Window::WndProc;
        wc.hIcon         = LoadIconW(hInst, MAKEINTRESOURCEW(DEFAULT_APPLICATION_RESOURCE_ID));
        wc.hCursor       = LoadCursorW(hInst, MAKEINTRESOURCEW(DEFAULT_APPLICATION_RESOURCE_ID));
        wc.hbrBackground = nullptr;  // 背景塗りつぶしなし（チラつき防止）
        wc.lpszMenuName  = nullptr;
        wc.lpszClassName = ClassName;
        wc.hIconSm       = LoadIconW(hInst, MAKEINTRESOURCEW(DEFAULT_APPLICATION_RESOURCE_ID));

        // ウィンドウクラスの登録
        if (!RegisterClassExW(&wc))
        {
            return false;
        }

        // ウィンドウスタイル
        auto style = WS_OVERLAPPEDWINDOW;

        // クライアント領域（ゲーム画面）のサイズから、ウィンドウ全体のサイズを計算
        RECT rc   = {};
        rc.right  = static_cast<LONG>(width);
        rc.bottom = static_cast<LONG>(height);
        AdjustWindowRect(&rc, style, FALSE);

        // 実際のウィンドウ幅・高さ
        int windowWidth  = rc.right - rc.left;
        int windowHeight = rc.bottom - rc.top;

        // 画面（プライマリモニタ）の中央位置を計算
        int screenWidth  = GetSystemMetrics(SM_CXSCREEN);
        int screenHeight = GetSystemMetrics(SM_CYSCREEN);
        int x            = (screenWidth - windowWidth) / 2;
        int y            = (screenHeight - windowHeight) / 2;

        // ウィンドウ生成
        auto hWnd = CreateWindowExW(0,
                                    ClassName,
                                    WindowName,
                                    style,
                                    x,             // 計算したX座標
                                    y,             // 計算したY座標
                                    windowWidth,   // 計算した幅
                                    windowHeight,  // 計算した高さ
                                    nullptr,
                                    nullptr,
                                    hInst,
                                    nullptr);

        if (hWnd == nullptr)
        {
            return false;
        }

        // ハンドルを保存
        {
            std::unique_lock lock(s_mtx);
            s_hInst = hInst;
            s_hWnd  = hWnd;

            s_width  = width;
            s_height = height;

            CalulateViewport(width, height);
        }

        // ウィンドウを表示
        ShowWindow(hWnd, SW_SHOWNORMAL);
        UpdateWindow(hWnd);
        SetFocus(hWnd);

        return true;
    }

    void Window::FinalizeWnd()
    {
        // ウィンドウの登録を解除
        HINSTANCE hInst;
        {
            std::shared_lock lock(s_mtx);
            hInst = s_hInst;
        }
        if (hInst != nullptr)
        {
            UnregisterClassW(ClassName, hInst);
        }

        {
            std::unique_lock lock(s_mtx);
            s_hInst = nullptr;
            s_hWnd  = nullptr;
        }
    }

    /// <summary>
    /// ウィンドウサイズの変更
    /// </summary>
    /// <param name="windowWidth">新しいウィンドウの幅</param>
    /// <param name="windowHeight">新しいウィンドウの高さ</param>
    void Window::ResizeWindow(uint32_t windowWidth, uint32_t windowHeight)
    {
        D3D11_VIEWPORT viewport;
        {
            std::unique_lock lock(s_mtx);

            CalulateViewport(windowWidth, windowHeight);
            viewport = s_viewport;
        }

        Render::RenderPipeline::Resize(static_cast<int>(windowWidth), static_cast<int>(windowHeight), viewport);
    }

    /// <summary>
    /// フルスクリーン切り替え
    /// </summary>
    /// <param name="hWnd">対象のウィンドウハンドル</param>
    void Window::ToggleFullscreen(HWND hWnd)
    {
        // スタイル定数の定義
        constexpr DWORD DW_STYLE_WINDOWED   = WS_OVERLAPPEDWINDOW;
        constexpr DWORD DW_STYLE_FULLSCREEN = WS_POPUP;

        bool currentIsFullscreen;
        {
            std::shared_lock lock(s_mtx);
            currentIsFullscreen = s_isFullscreen;
        }

        if (!currentIsFullscreen)
        {
            // --- フルスクリーンへ移行 ---

            WINDOWPLACEMENT tempPlace = {sizeof(WINDOWPLACEMENT)};
            GetWindowPlacement(hWnd, &tempPlace);

            HMONITOR hMonitor = MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST);
            MONITORINFO mi    = {sizeof(mi)};
            GetMonitorInfo(hMonitor, &mi);

            // ウィンドウスタイル変更（枠なしへ）
            SetWindowLongPtr(hWnd, GWL_STYLE, DW_STYLE_FULLSCREEN);

            // ウィンドウサイズをモニタ全体に設定
            SetWindowPos(hWnd,
                         HWND_TOP,
                         mi.rcMonitor.left,
                         mi.rcMonitor.top,
                         mi.rcMonitor.right - mi.rcMonitor.left,
                         mi.rcMonitor.bottom - mi.rcMonitor.top,
                         SWP_FRAMECHANGED | SWP_NOOWNERZORDER | SWP_SHOWWINDOW);

            {
                std::unique_lock lock(s_mtx);
                s_wndPlace     = tempPlace;  // 復帰用を保存
                s_isFullscreen = true;
            }
        }
        else
        {
            // --- ウィンドウモードへ復帰 ---

            WINDOWPLACEMENT tempPlace;
            {
                std::shared_lock lock(s_mtx);
                tempPlace = s_wndPlace;
            }

            // ウィンドウスタイルを元に戻す
            SetWindowLongPtr(hWnd, GWL_STYLE, DW_STYLE_WINDOWED);

            // 保存しておいた位置とサイズを復元
            SetWindowPlacement(hWnd, &tempPlace);

            SetWindowPos(
                hWnd,
                nullptr,
                0,
                0,
                0,
                0,
                SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED | SWP_SHOWWINDOW);

            {
                std::unique_lock lock(s_mtx);
                s_isFullscreen = false;
            }
        }
    }

    /// <summary>
    /// ビューポートの計算を行う内部関数
    /// </summary>
    /// <param name="windowWidth">ウィンドウの幅</param>
    /// <param name="windowHeight">ウィンドウの高さ</param>
    void Window::CalulateViewport(uint32_t windowWidth, uint32_t windowHeight)
    {
        // ビューポート調整（アスペクト比を維持）
        float windowAspect = static_cast<float>(windowWidth) / static_cast<float>(windowHeight);
        float targetAspect = static_cast<float>(s_width) / static_cast<float>(s_height);

        D3D11_VIEWPORT vi {};

        if (windowAspect > targetAspect)
        {
            // ウィンドウが横長
            vi.Height   = static_cast<float>(windowHeight);
            vi.Width    = vi.Height * targetAspect;
            vi.TopLeftX = (windowWidth - vi.Width) / 2.0f;
            vi.TopLeftY = 0.0f;
        }
        else
        {
            // ウィンドウが縦長
            vi.Width    = static_cast<float>(windowWidth);
            vi.Height   = vi.Width / targetAspect;
            vi.TopLeftX = 0.0f;
            vi.TopLeftY = (windowHeight - vi.Height) / 2.0f;
        }

        vi.MinDepth = 0.0f;
        vi.MaxDepth = 1.0f;
        s_viewport  = vi;
    }

    /// <summary>
    /// ウィンドウプロシージャ
    /// </summary>
    /// <param name="hWnd">ウィンドウのハンドル</param>
    /// <param name="uMsg">メッセージID</param>
    /// <param name="wParam">メッセージの追加情報（WPARAM型）</param>
    /// <param name="lParam">メッセージの追加情報（LPARAM型）</param>
    /// <returns>ウィンドウプロシージャの処理結果</returns>
    LRESULT CALLBACK Window::WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
    {
#ifdef _DEBUG
        if (ImGui_ImplWin32_WndProcHandler(hWnd, uMsg, wParam, lParam))
        {
            return true;
        }
#endif

        switch (uMsg)
        {
            // --- アプリケーション終了フロー ---
            case WM_DESTROY:
                PostQuitMessage(0);
                return 0;

            // --- 終了確認 ---
            case WM_CLOSE:
                if (MessageBoxW(nullptr, L"終了しますか？", L"確認", MB_OKCANCEL) == IDOK)
                {
                    DestroyWindow(hWnd);
                }
                return 0;

            // --- キー入力制御---
            case WM_KEYDOWN:
                if (wParam == VK_ESCAPE)
                {
                    PostMessage(hWnd, WM_CLOSE, 0, 0);
                }
                else if (wParam == VK_F11)
                {
                    ToggleFullscreen(hWnd);
                }
                break;

            // --- ウィンドウステート制御・安全性確保 ---
            case WM_ACTIVATE:
            {
                // フルスクリーン時、非アクティブになったら最小化してフォーカスを譲る
                if (LOWORD(wParam) == WA_INACTIVE && IsFullscreen())
                {
                    ShowWindow(hWnd, SW_MINIMIZE);
                }
                return 0;
            }

            case WM_SIZE:
                if (wParam != SIZE_MINIMIZED)
                {
                    int width  = LOWORD(lParam);
                    int height = HIWORD(lParam);

                    if (width == 0 || height == 0)
                    {
                        break;
                    }

                    ResizeWindow(width, height);
                }
                break;

            case WM_SIZING:
            {
                auto pRect = reinterpret_cast<RECT*>(lParam);

                // ウィンドウの枠サイズを取得（クライアント領域との差分）
                RECT clientRect = {};
                GetClientRect(hWnd, &clientRect);
                RECT windowRect = {};
                GetWindowRect(hWnd, &windowRect);

                int frameW = (windowRect.right - windowRect.left) - (clientRect.right - clientRect.left);
                int frameH = (windowRect.bottom - windowRect.top) - (clientRect.bottom - clientRect.top);

                // クライアント領域のサイズ
                int clientW = (pRect->right - pRect->left) - frameW;
                int clientH = (pRect->bottom - pRect->top) - frameH;

                // ドラッグ方向に応じて基準辺を決定し、16:9 に補正
                switch (wParam)
                {
                    case WMSZ_LEFT:
                    case WMSZ_RIGHT:
                    case WMSZ_TOPLEFT:
                    case WMSZ_BOTTOMLEFT:
                    case WMSZ_TOPRIGHT:
                    case WMSZ_BOTTOMRIGHT:
                        // 横辺基準 → 高さを合わせる
                        clientH = clientW * 9 / 16;
                        break;

                    case WMSZ_TOP:
                    case WMSZ_BOTTOM:
                        // 縦辺基準 → 幅を合わせる
                        clientW = clientH * 16 / 9;
                        break;
                }

                // 補正後のウィンドウサイズを書き戻す（右・下を動かす）
                pRect->right  = pRect->left + clientW + frameW;
                pRect->bottom = pRect->top + clientH + frameH;

                return TRUE;
            }

            case WM_GETMINMAXINFO:
                // ウィンドウの縮小限界を設定（極端な縮小によるレイアウト崩れ防止）
                {
                    auto pInfo              = reinterpret_cast<MINMAXINFO*>(lParam);
                    pInfo->ptMinTrackSize.x = 640;
                    pInfo->ptMinTrackSize.y = 480;
                }
                return 0;

            // --- Windows仕様の回避（フリーズ・ビープ音対策） ---
            case WM_SYSCOMMAND:
                // Alt/F10キーによるシステムメニュー（メニューモード）突入を防止
                // メニューモードに入るとメインループが停止するため無視する
                if ((wParam & 0xfff0) == SC_KEYMENU)
                {
                    return 0;
                }
                return DefWindowProcW(hWnd, uMsg, wParam, lParam);

            case WM_MENUCHAR:
                // ショートカット以外の Alt+キー 押下時のビープ音を抑制
                return MAKELRESULT(0, MNC_CLOSE);

            // --- 高DPI (Per-Monitor DPI) 対応 ---
            case WM_DPICHANGED:
                // 異なるDPIスケールのモニタへ移動時、推奨サイズへ自動調整
                {
                    auto rect = reinterpret_cast<RECT*>(lParam);
                    SetWindowPos(hWnd,
                                 nullptr,
                                 rect->left,
                                 rect->top,
                                 rect->right - rect->left,
                                 rect->bottom - rect->top,
                                 SWP_NOZORDER | SWP_NOACTIVATE);
                }
                return 0;

            default:
                return DefWindowProcW(hWnd, uMsg, wParam, lParam);
        }

        return 0;
    }
}  // namespace System
