//インクルード=================================================
#include "RenderSystem.h"

#include "engine/system/Window.h"
#include "engine/system/debug/DebugLogger.h"

namespace System
{
    namespace Render
    {
        /// <summary>
        /// DirectXの起動
        /// </summary>
        /// <returns>起動に成功したかどうか</returns>
        bool RenderSystem::BootDirectX()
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
                                               m_pSwapChain.GetAddressOf(),
                                               m_pDevice.GetAddressOf(),
                                               &m_featureLevel,
                                               m_pDeviceContext.GetAddressOf());
            if (FAILED(hr))
            {
                System::Debug::DebugLogger::ErrorToMessageBox("Failed to create Direct3D device and swap chain: "
                                                              + std::to_string(hr));
                return false;
            }

            return true;
        }

        /// <summary>
        /// 描画システムの終了処理
        /// </summary>
        void RenderSystem::ShutdownDirectX()
        {
            if (m_pDeviceContext)
            {
                m_pDeviceContext->ClearState();
            }
        }

        /// <summary>
        /// スワップチェインのバッファを画面に表示する
        /// </summary>
        void RenderSystem::Present()
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            if (m_pSwapChain)
            {
                m_pSwapChain->Present(1, 0);
            }
        }

        /// <summary>
        /// スワップチェインのバッファサイズを変更する
        /// </summary>
        /// <param name="width">新しい幅</param>
        /// <param name="height">新しい高さ</param>
        /// <returns>変更できたかどうか</returns>
        HRESULT RenderSystem::ResizeSwapChain(int width, int height)
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            if (!m_pSwapChain)
            {
                return S_FALSE;
            }

            return m_pSwapChain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);
        }
    }  // namespace Render
}  // namespace System
