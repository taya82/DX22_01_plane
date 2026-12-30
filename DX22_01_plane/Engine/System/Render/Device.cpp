//インクルード=================================================
#include "Device.h"
#include <d3d11.h>

#include <wrl/client.h>

#include "Engine/System/Debug/Logger.h"
#include "Engine/System/Debug/Profiler.h"
#include "Engine/System/Window/Window.h"

#pragma comment(lib, "DirectXTK.lib")
#pragma comment(lib, "d3d11.lib")

using Microsoft::WRL::ComPtr;

namespace System
{
    namespace Render
    {
        namespace
        {
            /// <summary>
            /// デバイスリソースをまとめた構造体
            /// </summary>
            struct DeviceResources
            {
                // Direct3Dのバージョン
                D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_11_0;

                // --- デバイス・コンテキスト・スワップチェイン ---
                ComPtr<ID3D11Device> pDevice;
                ComPtr<ID3D11DeviceContext> pDeviceContext;
                ComPtr<IDXGISwapChain> pSwapChain;
                bool vSync = false;  // 通常はTimerでFPSの上限を制御する
            } g;
        }  // namespace

        /// <summary>
        /// DirectXの起動
        /// </summary>
        /// <returns>起動に成功したかどうか</returns>
        bool BootDirectX()
        {
            HRESULT hr = S_OK;

            // デバイス、スワップチェーン作成
            DXGI_SWAP_CHAIN_DESC swapChainDesc {};
            swapChainDesc.BufferCount                        = 1;
            swapChainDesc.BufferDesc.Width                   = Window::GetWidth();
            swapChainDesc.BufferDesc.Height                  = Window::GetHeight();
            swapChainDesc.BufferDesc.Format                  = DXGI_FORMAT_R8G8B8A8_UNORM;
            swapChainDesc.BufferDesc.RefreshRate.Numerator   = 60;
            swapChainDesc.BufferDesc.RefreshRate.Denominator = 1;
            swapChainDesc.BufferUsage                        = DXGI_USAGE_RENDER_TARGET_OUTPUT;
            swapChainDesc.OutputWindow                       = Window::GetWindow();
            swapChainDesc.SampleDesc.Count                   = 1;
            swapChainDesc.SampleDesc.Quality                 = 0;
            swapChainDesc.Windowed                           = TRUE;

            // デバイスとスワップチェインを同時に作成する関数の呼び出し
            hr = D3D11CreateDeviceAndSwapChain(nullptr,
                                               D3D_DRIVER_TYPE_HARDWARE,
                                               nullptr,
                                               0,
                                               nullptr,
                                               0,
                                               D3D11_SDK_VERSION,
                                               &swapChainDesc,
                                               g.pSwapChain.GetAddressOf(),
                                               g.pDevice.GetAddressOf(),
                                               &g.featureLevel,
                                               g.pDeviceContext.GetAddressOf());
            if (FAILED(hr))
            {
                System::Debug::Logger::ErrorToMessageBox("Failed to create Direct3D device and swap chain: " + std::to_string(hr));
                return false;
            }

            return true;
        }

        /// <summary>
        /// 描画システムの終了処理
        /// </summary>
        void ShutdownDirectX()
        {
            if (g.pDeviceContext)
            {
                g.pDeviceContext->ClearState();
            }
        }

        /// <summary>
        /// スワップチェインのバッファを画面に表示する
        /// </summary>
        void Present()
        {
            if (g.pSwapChain)
            {
                PROFILE_COUNT(vSync = g.vSync);
                g.pSwapChain->Present(g.vSync ? 1 : 0, 0);
            }
        }

        /// <summary>
        /// 垂直同期の設定を取得する
        /// </summary>
        /// <returns>垂直同期が有効な場合はtrue</returns>
        bool IsVSyncEnabled()
        {
            return g.vSync;
        }

        /// <summary>
        /// 次の画面表示から垂直同期の設定を変更する
        /// </summary>
        /// <param name="enabled">垂直同期を有効にする場合はtrue</param>
        void SetVSyncEnabled(bool enabled)
        {
            g.vSync = enabled;
        }

        /// <summary>
        /// スワップチェインのバッファサイズを変更する
        /// </summary>
        /// <param name="width">新しい幅</param>
        /// <param name="height">新しい高さ</param>
        /// <returns>変更できたかどうか</returns>
        HRESULT ResizeSwapChain(int width, int height)
        {
            if (!g.pSwapChain)
            {
                return S_FALSE;
            }

            return g.pSwapChain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);
        }

        /// <summary>
        /// デバイスを取得する
        /// </summary>
        /// <returns>デバイスのポインタ</returns>
        my::observer_ptr<ID3D11Device> GetDevice()
        {
            return g.pDevice.Get();
        }

        /// <summary>
        /// デバイスコンテキストを取得する
        /// </summary>
        /// <returns>デバイスコンテキストのポインタ</returns>
        my::observer_ptr<ID3D11DeviceContext> GetDeviceContext()
        {
            return g.pDeviceContext.Get();
        }

        /// <summary>
        /// スワップチェインを取得する
        /// </summary>
        /// <returns>スワップチェインのポインタ</returns>
        my::observer_ptr<IDXGISwapChain> GetSwapChain()
        {
            return g.pSwapChain.Get();
        }
    }  // namespace Render
}  // namespace System
