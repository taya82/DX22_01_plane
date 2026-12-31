//インクルード=================================================
#include "Window.h"

#include <external/ImGui/imgui.h>
#include <string>
#include <utility>

// ImGuiのWin32プロシージャハンドラ(マウス対応)
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

constexpr wchar_t ClassName[] = L"ApplicationWindow";  // ウィンドウクラス名

namespace System
{
    namespace Window
    {
        namespace
        {
            /// <summary>
            /// ウィンドウのリソースをまとめた構造体
            /// </summary>
            struct WindowResources
            {
                HINSTANCE hInst = nullptr;  // インスタンスハンドル
                HWND hWnd       = nullptr;  // ウィンドウハンドル

                uint32_t width  = 0;
                uint32_t height = 0;

                // カーソル制御用
                bool isCursorVisible = true;

                // フルスクリーン制御用
                bool isFullscreen        = false;                      // 現在フルスクリーンかどうか
                WINDOWPLACEMENT wndPlace = {sizeof(WINDOWPLACEMENT)};  // ウィンドウモード時の位置保存用

                ResizeCallback resizeCallback;
            } g;

            /// <summary>
            /// ウィンドウプロシージャ
            /// </summary>
            /// <param name="hWnd">ウィンドウのハンドル</param>
            /// <param name="uMsg">メッセージID</param>
            /// <param name="wParam">メッセージの追加情報（WPARAM型）</param>
            /// <param name="lParam">メッセージの追加情報（LPARAM型）</param>
            /// <returns>ウィンドウプロシージャの処理結果</returns>
            LRESULT CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
            {
                if (ImGui_ImplWin32_WndProcHandler(hWnd, uMsg, wParam, lParam))
                {
                    return true;
                }

                switch (uMsg)
                {
                    // --- アプリケーション終了フロー ---
                    case WM_DESTROY:
                        SetCursorVisible(true);
                        // 終了処理から破棄した場合は、次のWM_QUITを残さない
                        if (hWnd == g.hWnd)
                        {
                            g.hWnd = nullptr;
                            PostQuitMessage(0);
                        }
                        return 0;

                    // --- 終了確認 ---
                    case WM_CLOSE:
                        SetCursorVisible(true);
                        if (MessageBoxW(nullptr, L"終了しますか？", L"確認", MB_OKCANCEL) == IDOK)
                        {
                            DestroyWindow(hWnd);
                        }
                        return 0;

                    // --- キー入力制御 ---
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
                        if (LOWORD(wParam) == WA_INACTIVE)
                        {
                            SetCursorVisible(true);

                            // フルスクリーン時、非アクティブになったら最小化してフォーカスを譲る
                            if (IsFullscreen())
                            {
                                ShowWindow(hWnd, SW_MINIMIZE);
                            }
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
        }  // namespace

        /// <summary>
        /// ウィンドウを初期化する
        /// </summary>
        /// <param name="windowTitle">ウィンドウのタイトル</param>
        /// <param name="width">ウィンドウの幅</param>
        /// <param name="height">ウィンドウの高さ</param>
        /// <param name="iconResourceId">アイコンのリソースID。0の場合は標準アイコンを使用する</param>
        /// <param name="cursorResourceId">カーソルのリソースID。0の場合は標準カーソルを使用する</param>
        /// <returns>初期化に成功したかどうか</returns>
        bool InitializeWnd(std::wstring_view windowTitle, uint32_t width, uint32_t height, uint16_t iconResourceId, uint16_t cursorResourceId)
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
            wc.hIcon         = iconResourceId != 0 ? LoadIconW(hInst, MAKEINTRESOURCEW(iconResourceId)) : nullptr;
            wc.hCursor       = cursorResourceId != 0 ? LoadCursorW(hInst, MAKEINTRESOURCEW(cursorResourceId)) : nullptr;
            wc.hbrBackground = nullptr;  // 背景塗りつぶしなし（チラつき防止）
            wc.lpszMenuName  = nullptr;
            wc.lpszClassName = ClassName;
            wc.hIconSm       = nullptr;  // hIconと同じリソースからWindowsが小さいサイズを選択

            if (!wc.hCursor)
            {
                wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
            }

            // ウィンドウクラスの登録
            if (!RegisterClassExW(&wc))
            {
                return false;
            }
            g.hInst = hInst;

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
            const std::wstring title(windowTitle);
            auto hWnd = CreateWindowExW(0,
                                        ClassName,
                                        title.c_str(),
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

            g.hWnd         = hWnd;
            g.width        = width;
            g.height       = height;
            g.isFullscreen = false;

            // ウィンドウを表示
            ShowWindow(hWnd, SW_SHOWNORMAL);
            UpdateWindow(hWnd);
            SetFocus(hWnd);

            return true;
        }

        /// <summary>
        /// ウィンドウを終了する
        /// </summary>
        void Window::FinalizeWnd()
        {
            g.resizeCallback = {};

            // 初期化失敗やコードからの終了要求では、ウィンドウがまだ残っている
            if (HWND hWnd = std::exchange(g.hWnd, nullptr))
            {
                DestroyWindow(hWnd);
            }

            if (g.hInst)
            {
                UnregisterClassW(ClassName, g.hInst);
                g.hInst = nullptr;
            }
        }

        /// <summary>
        /// ウィンドウサイズの変更
        /// </summary>
        /// <param name="windowWidth">新しいウィンドウの幅</param>
        /// <param name="windowHeight">新しいウィンドウの高さ</param>
        void Window::ResizeWindow(uint32_t windowWidth, uint32_t windowHeight)
        {
            if (windowWidth == 0 || windowHeight == 0)
            {
                return;
            }

            ResizeCallback callback = g.resizeCallback;

            if (callback)
            {
                callback(windowWidth, windowHeight);
            }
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

            bool currentIsFullscreen = g.isFullscreen;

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

                g.wndPlace     = tempPlace;  // 復帰用を保存
                g.isFullscreen = true;
            }
            else
            {
                // --- ウィンドウモードへ復帰 ---

                WINDOWPLACEMENT tempPlace = g.wndPlace;

                // ウィンドウスタイルを元に戻す
                SetWindowLongPtr(hWnd, GWL_STYLE, DW_STYLE_WINDOWED);

                // 保存しておいた位置とサイズを復元
                SetWindowPlacement(hWnd, &tempPlace);

                SetWindowPos(hWnd,
                             nullptr,
                             0,
                             0,
                             0,
                             0,
                             SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED | SWP_SHOWWINDOW);

                g.isFullscreen = false;
            }
        }

        /// <summary>
        /// フルスクリーンかどうかを取得する
        /// </summary>
        /// <returns>フルスクリーンかどうか</returns>
        bool IsFullscreen()
        {
            return g.isFullscreen;
        }

        /// <summary>
        /// ウィンドウの幅を取得する
        /// </summary>
        /// <returns>ウィンドウの幅</returns>
        uint32_t GetWidth()
        {
            return g.width;
        }

        /// <summary>
        /// ウィンドウの高さを取得する
        /// </summary>
        /// <returns>ウィンドウの高さ</returns>
        uint32_t GetHeight()
        {
            return g.height;
        }

        /// <summary>
        /// ウィンドウのハンドルを取得する
        /// </summary>
        /// <returns>ウィンドウのハンドル</returns>
        HWND GetWindow()
        {
            return g.hWnd;
        }

        /// <summary>
        /// ゲーム画面のカーソルの表示を切り替える
        /// </summary>
        /// <param name="visible">表示するかどうか</param>
        void SetCursorVisible(bool visible)
        {
            // ShowCursorの表示カウントは切り替え時だけ変更する
            if (g.isCursorVisible == visible)
            {
                return;
            }

            if (!visible)
            {
                // 非アクティブ時やゲーム画面外ではカーソルを隠さない
                POINT position {};
                if (GetForegroundWindow() != g.hWnd || !GetCursorPos(&position) || WindowFromPoint(position) != g.hWnd)
                {
                    return;
                }

                RECT clientRect {};
                if (!ScreenToClient(g.hWnd, &position) || !GetClientRect(g.hWnd, &clientRect) || !PtInRect(&clientRect, position))
                {
                    return;
                }
            }

            ShowCursor(visible);
            g.isCursorVisible = visible;
        }

        /// <summary>
        /// ウィンドウのリサイズ時に呼び出されるコールバックを設定する
        /// </summary>
        /// <param name="callback">リサイズ時に呼び出されるコールバック関数</param>
        void SetResizeCallback(ResizeCallback callback)
        {
            g.resizeCallback = std::move(callback);
        }
    }  // namespace Window
}  // namespace System
