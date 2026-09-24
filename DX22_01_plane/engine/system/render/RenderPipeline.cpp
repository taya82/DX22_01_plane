//インクルード=================================================
#include "RenderPipeline.h"
#include <d3d11.h>

#include <array>
#include <mutex>

#include "RenderSystem.h"
#include "engine/system/Window.h"
#include "engine/system/debug/DebugLogger.h"

using Microsoft::WRL::ComPtr;

namespace System
{
    namespace Render
    {
        namespace
        {
            using BlendStateArray =
                std::array<ComPtr<ID3D11BlendState>, static_cast<size_t>(BlendState::MAX_BLENDSTATE)>;

            // レンダーターゲット・デプスステンシル
            ComPtr<ID3D11RenderTargetView> pRenderTargetView;
            ComPtr<ID3D11DepthStencilView> pDepthStencilView;

            // デプスステンシルステート
            ComPtr<ID3D11DepthStencilState> pDepthStateEnable;
            ComPtr<ID3D11DepthStencilState> pDepthStateDisable;

            // ブレンドステート配列
            BlendStateArray pBlendStates;
            // ATC 用ブレンドステート
            ComPtr<ID3D11BlendState> pBlendStateATC;

            std::recursive_mutex mtx;

            /// <summary>
            /// RTV・DSV を生成する
            /// </summary>
            /// <param name="pDevice">デバイスへのポインタ</param>
            /// <param name="pSwapChain">スワップチェインへのポインタ</param>
            /// <returns>リソースの作成に成功したかどうか</returns>
            [[nodiscard]] HRESULT CreateRenderAndDepthResources(my::observer_ptr<ID3D11Device> pDevice,
                                                                my::observer_ptr<IDXGISwapChain> pSwapChain)
            {
                // バックバッファから RTV を生成
                ComPtr<ID3D11Texture2D> pBackBuffer;
                HRESULT hr = pSwapChain->GetBuffer(0, IID_PPV_ARGS(pBackBuffer.GetAddressOf()));
                if (FAILED(hr))
                {
                    return hr;
                }

                hr = pDevice->CreateRenderTargetView(pBackBuffer.Get(),
                                                     nullptr,
                                                     pRenderTargetView.ReleaseAndGetAddressOf());
                if (FAILED(hr))
                {
                    return hr;
                }

                D3D11_TEXTURE2D_DESC backBufferDesc {};
                pBackBuffer->GetDesc(&backBufferDesc);

                // デプスステンシルを生成
                D3D11_TEXTURE2D_DESC depthDesc {};
                depthDesc.Width              = backBufferDesc.Width;
                depthDesc.Height             = backBufferDesc.Height;
                depthDesc.MipLevels          = 1;
                depthDesc.ArraySize          = 1;
                depthDesc.Format             = DXGI_FORMAT_D16_UNORM;
                depthDesc.SampleDesc.Count   = 1;
                depthDesc.SampleDesc.Quality = 0;
                depthDesc.Usage              = D3D11_USAGE_DEFAULT;
                depthDesc.BindFlags          = D3D11_BIND_DEPTH_STENCIL;

                ComPtr<ID3D11Texture2D> pDepthTexture;
                hr = pDevice->CreateTexture2D(&depthDesc, nullptr, pDepthTexture.GetAddressOf());
                if (FAILED(hr))
                {
                    return hr;
                }

                D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc {};
                dsvDesc.Format        = depthDesc.Format;
                dsvDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
                dsvDesc.Flags         = 0;

                hr = pDevice->CreateDepthStencilView(pDepthTexture.Get(),
                                                     &dsvDesc,
                                                     pDepthStencilView.ReleaseAndGetAddressOf());
                return hr;
            }
        }  // namespace

        /// <summary>
        /// パイプラインの初期化
        /// </summary>
        bool ConstructionPipeline()
        {
            my::observer_ptr<ID3D11Device> pDevice         = GetDevice();
            my::observer_ptr<ID3D11DeviceContext> pContext = GetDeviceContext();
            my::observer_ptr<IDXGISwapChain> pSwapChain    = GetSwapChain();

            // レンダーターゲット・デプスステンシル生成
            HRESULT hr = CreateRenderAndDepthResources(pDevice, pSwapChain);
            if (FAILED(hr))
            {
                System::Debug::DebugLogger::ErrorToMessageBox("Failed to create render and depth resources: "
                                                              + std::to_string(hr));
                return false;
            }

            // ビューポート設定
            D3D11_VIEWPORT viewport {};
            viewport.Width    = static_cast<FLOAT>(Window::GetWidth());
            viewport.Height   = static_cast<FLOAT>(Window::GetHeight());
            viewport.MinDepth = 0.0f;
            viewport.MaxDepth = 1.0f;
            viewport.TopLeftX = 0;
            viewport.TopLeftY = 0;
            pContext->RSSetViewports(1, &viewport);

            // ラスタライザーステート
            D3D11_RASTERIZER_DESC rasterizerDesc {};
            rasterizerDesc.FillMode          = D3D11_FILL_SOLID;
            rasterizerDesc.CullMode          = D3D11_CULL_BACK;
            rasterizerDesc.DepthClipEnable   = TRUE;
            rasterizerDesc.MultisampleEnable = FALSE;

            ComPtr<ID3D11RasterizerState> rs;
            pDevice->CreateRasterizerState(&rasterizerDesc, rs.GetAddressOf());
            pContext->RSSetState(rs.Get());

            // ブレンドステート生成（BS_NONE）
            D3D11_BLEND_DESC blendDesc {};
            blendDesc.AlphaToCoverageEnable                 = FALSE;
            blendDesc.IndependentBlendEnable                = TRUE;
            blendDesc.RenderTarget[0].BlendEnable           = FALSE;
            blendDesc.RenderTarget[0].SrcBlend              = D3D11_BLEND_SRC_ALPHA;
            blendDesc.RenderTarget[0].DestBlend             = D3D11_BLEND_INV_SRC_ALPHA;
            blendDesc.RenderTarget[0].BlendOp               = D3D11_BLEND_OP_ADD;
            blendDesc.RenderTarget[0].SrcBlendAlpha         = D3D11_BLEND_ONE;
            blendDesc.RenderTarget[0].DestBlendAlpha        = D3D11_BLEND_ZERO;
            blendDesc.RenderTarget[0].BlendOpAlpha          = D3D11_BLEND_OP_ADD;
            blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

            hr = pDevice->CreateBlendState(&blendDesc, pBlendStates[0].GetAddressOf());
            if (FAILED(hr))
            {
                System::Debug::DebugLogger::ErrorToMessageBox("Failed to create blend state: " + std::to_string(hr));
                return false;
            }

            // BS_ALPHABLEND
            blendDesc.RenderTarget[0].BlendEnable = TRUE;
            hr = pDevice->CreateBlendState(&blendDesc, pBlendStates[1].GetAddressOf());
            if (FAILED(hr))
            {
                System::Debug::DebugLogger::ErrorToMessageBox("Failed to create blend state: " + std::to_string(hr));
                return false;
            }

            // BS_ADDITIVE
            blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
            hr                                  = pDevice->CreateBlendState(&blendDesc, pBlendStates[2].GetAddressOf());
            if (FAILED(hr))
            {
                System::Debug::DebugLogger::ErrorToMessageBox("Failed to create blend state: " + std::to_string(hr));
                return false;
            }

            // BS_SUBTRACTION
            blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_REV_SUBTRACT;
            hr                                = pDevice->CreateBlendState(&blendDesc, pBlendStates[3].GetAddressOf());
            if (FAILED(hr))
            {
                System::Debug::DebugLogger::ErrorToMessageBox("Failed to create blend state: " + std::to_string(hr));
                return false;
            }

            SetBlendState(BlendState::BS_ALPHABLEND);

            // デプスステンシルステート（深度有効）
            D3D11_DEPTH_STENCIL_DESC depthStencilDesc {};
            depthStencilDesc.DepthEnable    = TRUE;
            depthStencilDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
            depthStencilDesc.DepthFunc      = D3D11_COMPARISON_LESS_EQUAL;
            depthStencilDesc.StencilEnable  = FALSE;

            hr = pDevice->CreateDepthStencilState(&depthStencilDesc, pDepthStateEnable.GetAddressOf());
            if (FAILED(hr))
            {
                System::Debug::DebugLogger::ErrorToMessageBox("Failed to create depth stencil state: "
                                                              + std::to_string(hr));
                return false;
            }

            // デプスステンシルステート（深度無効）
            depthStencilDesc.DepthEnable    = FALSE;
            depthStencilDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
            hr = pDevice->CreateDepthStencilState(&depthStencilDesc, pDepthStateDisable.GetAddressOf());
            if (FAILED(hr))
            {
                System::Debug::DebugLogger::ErrorToMessageBox("Failed to create depth stencil state: "
                                                              + std::to_string(hr));
                return false;
            }

            pContext->OMSetDepthStencilState(pDepthStateEnable.Get(), 0);

            // サンプラーステート
            D3D11_SAMPLER_DESC smpDesc {};
            smpDesc.Filter        = D3D11_FILTER_ANISOTROPIC;
            smpDesc.AddressU      = D3D11_TEXTURE_ADDRESS_WRAP;
            smpDesc.AddressV      = D3D11_TEXTURE_ADDRESS_WRAP;
            smpDesc.AddressW      = D3D11_TEXTURE_ADDRESS_WRAP;
            smpDesc.MaxAnisotropy = 4;
            smpDesc.MaxLOD        = D3D11_FLOAT32_MAX;

            ComPtr<ID3D11SamplerState> pSamplerState;
            hr = pDevice->CreateSamplerState(&smpDesc, pSamplerState.GetAddressOf());
            if (FAILED(hr))
            {
                System::Debug::DebugLogger::ErrorToMessageBox("Failed to create sampler state: " + std::to_string(hr));
                return false;
            }

            pContext->PSSetSamplers(0, 1, pSamplerState.GetAddressOf());

            return true;
        }

        /// <summary>
        /// パイプラインの終了処理
        /// </summary>
        void FinalizePipeline()
        {
            std::lock_guard<std::recursive_mutex> lock(mtx);

            pRenderTargetView.Reset();
            pDepthStencilView.Reset();
            pDepthStateEnable.Reset();
            pDepthStateDisable.Reset();
            for (auto& blendState : pBlendStates)
            {
                blendState.Reset();
            }
            pBlendStateATC.Reset();
        }

        /// <summary>
        /// 描画前の処理
        /// </summary>
        void Begin()
        {
            std::lock_guard<std::recursive_mutex> lock(mtx);

            my::observer_ptr<ID3D11DeviceContext> pContext = GetDeviceContext();

            float clearColor[4] = {0.10f, 0.18f, 0.55f, 1.0f};

            ResetRenderTarget();
            pContext->ClearRenderTargetView(pRenderTargetView.Get(), clearColor);
            pContext->ClearDepthStencilView(pDepthStencilView.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
        }

        /// <summary>
        /// 描画後の処理
        /// </summary>
        void End()
        {
            Present();
        }

        /// <summary>
        /// 画面のサイズ更新
        /// </summary>
        /// <param name="width">変更後の横幅</param>
        /// <param name="height">変更後の縦幅</param>
        /// <param name="vi">更新後のビューポート</param>
        /// <returns>更新に成功したかどうか</returns>
        HRESULT Resize(int width, int height, D3D11_VIEWPORT vi)
        {
            std::lock_guard<std::recursive_mutex> lock(mtx);

            my::observer_ptr<ID3D11Device> pDevice      = GetDevice();
            my::observer_ptr<IDXGISwapChain> pSwapChain = GetSwapChain();

            // スワップチェインが存在しない場合は処理しない
            if (!pSwapChain)
            {
                return S_FALSE;
            }

            // RT・デプスを解放してからスワップチェインをリサイズ
            pRenderTargetView.Reset();
            pDepthStencilView.Reset();

            HRESULT hr = ResizeSwapChain(width, height);
            if (FAILED(hr))
            {
                return hr;
            }

            hr = CreateRenderAndDepthResources(pDevice, pSwapChain);
            if (FAILED(hr))
            {
                return hr;
            }

            GetDeviceContext()->RSSetViewports(1, &vi);

            return S_OK;
        }

        /// <summary>
        /// 深度テストの有効・無効を切り替える
        /// </summary>
        /// <param name="enable">有効にするかどうか</param>
        void SetDepthEnable(bool enable)
        {
            std::lock_guard<std::recursive_mutex> lock(mtx);

            ID3D11DepthStencilState* pState = enable ? pDepthStateEnable.Get() : pDepthStateDisable.Get();
            GetDeviceContext()->OMSetDepthStencilState(pState, 0);
        }

        /// <summary>
        /// ATC ブレンドステートの切り替え
        /// </summary>
        /// <param name="enable">有効にするかどうか</param>
        void SetATCEnable(bool enable)
        {
            std::lock_guard<std::recursive_mutex> lock(mtx);

            const my::observer_ptr<float> pBlendFactor = nullptr;
            UINT sampleMask                            = 0xffffffff;

            ID3D11BlendState* pState = enable ? pBlendStateATC.Get() : pBlendStates[0].Get();
            GetDeviceContext()->OMSetBlendState(pState, pBlendFactor.get(), sampleMask);
        }

        /// <summary>
        /// ブレンドステートの設定
        /// </summary>
        /// <param name="state">設定するブレンドステート</param>
        void SetBlendState(BlendState state)
        {
            std::lock_guard<std::recursive_mutex> lock(mtx);

            if (state >= BlendState::BS_NONE && state < BlendState::MAX_BLENDSTATE)
            {
                size_t index = static_cast<size_t>(state);
                GetDeviceContext()->OMSetBlendState(pBlendStates[index].Get(), nullptr, 0xffffffff);
            }
        }

        /// <summary>
        /// カリングの有効・無効を切り替える
        /// </summary>
        /// <param name="cullflag">有効にするかどうか</param>
        void DisableCulling(bool cullflag)
        {
            D3D11_RASTERIZER_DESC rasterizerDesc {};
            rasterizerDesc.FillMode              = D3D11_FILL_SOLID;
            rasterizerDesc.CullMode              = cullflag ? D3D11_CULL_BACK : D3D11_CULL_NONE;
            rasterizerDesc.FrontCounterClockwise = FALSE;
            rasterizerDesc.DepthBias             = 0;
            rasterizerDesc.SlopeScaledDepthBias  = 0.0f;
            rasterizerDesc.DepthClipEnable       = TRUE;
            rasterizerDesc.ScissorEnable         = FALSE;
            rasterizerDesc.MultisampleEnable     = FALSE;
            rasterizerDesc.AntialiasedLineEnable = FALSE;

            ComPtr<ID3D11RasterizerState> pRasterizerState;
            HRESULT hr = GetDevice()->CreateRasterizerState(&rasterizerDesc, pRasterizerState.GetAddressOf());
            if (FAILED(hr))
            {
                return;
            }

            GetDeviceContext()->RSSetState(pRasterizerState.Get());
        }

        /// <summary>
        /// 塗りつぶしモードの設定
        /// </summary>
        /// <param name="FillMode">設定する塗りつぶしモード</param>
        void SetFillMode(D3D11_FILL_MODE FillMode)
        {
            D3D11_RASTERIZER_DESC rasterizerDesc {};
            rasterizerDesc.FillMode          = FillMode;
            rasterizerDesc.CullMode          = D3D11_CULL_BACK;
            rasterizerDesc.DepthClipEnable   = TRUE;
            rasterizerDesc.MultisampleEnable = FALSE;

            ComPtr<ID3D11RasterizerState> rs;
            GetDevice()->CreateRasterizerState(&rasterizerDesc, rs.GetAddressOf());
            GetDeviceContext()->RSSetState(rs.Get());
        }

        /// <summary>
        /// 任意のレンダーターゲットに切り替える
        /// </summary>
        /// <param name="pRTV">設定するレンダーターゲットビュー</param>
        /// <param name="pDSV">設定するデプスステンシルビュー</param>
        void SetRenderTarget(my::observer_ptr<ID3D11RenderTargetView> pRTV,
                             my::observer_ptr<ID3D11DepthStencilView> pDSV)
        {
            std::lock_guard<std::recursive_mutex> lock(mtx);

            ID3D11RenderTargetView* rtv = pRTV.get();
            GetDeviceContext()->OMSetRenderTargets(1, &rtv, pDSV.get());
        }

        /// <summary>
        /// バックバッファに戻す
        /// </summary>
        void ResetRenderTarget()
        {
            std::lock_guard<std::recursive_mutex> lock(mtx);

            GetDeviceContext()->OMSetRenderTargets(1, pRenderTargetView.GetAddressOf(), pDepthStencilView.Get());
        }
    }  // namespace Render
}  // namespace System