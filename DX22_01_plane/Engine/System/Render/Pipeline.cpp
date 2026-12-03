//インクルード=================================================
#include "Pipeline.h"
#include <d3d11.h>

#include <array>
#include <wrl/client.h>

#include "Device.h"
#include "Engine/System/Debug/Logger.h"
#include "Engine/System/Window/Window.h"

using Microsoft::WRL::ComPtr;

namespace System
{
    namespace Render
    {
        namespace
        {
            using BlendStateArray = std::array<ComPtr<ID3D11BlendState>, static_cast<size_t>(BlendState::MAX_BLENDSTATE)>;

            /// <summary>
            /// レンダリングに必要なリソースをまとめた構造体
            /// </summary>
            struct RenderResources
            {
                // レンダーターゲット・デプスステンシル
                ComPtr<ID3D11RenderTargetView> pRenderTargetView;
                ComPtr<ID3D11DepthStencilView> pDepthStencilView;

                // デプスステンシルステート
                ComPtr<ID3D11DepthStencilState> pDepthStateEnable;
                ComPtr<ID3D11DepthStencilState> pDepthStateDisable;
                ComPtr<ID3D11DepthStencilState> pDepthStateReadOnly;
                ComPtr<ID3D11RasterizerState> pRasterizerDoubleSided;

                // ブレンドステート配列
                BlendStateArray pBlendStates;
                // ATC 用ブレンドステート
                ComPtr<ID3D11BlendState> pBlendStateATC;

                // ビューポート
                D3D11_VIEWPORT viewport {};

                // 基準アスペクト比
                float targetAspect = 0.0f;
            } g;

            /// <summary>
            /// RTV・DSV を生成する
            /// </summary>
            /// <param name="pDevice">デバイスへのポインタ</param>
            /// <param name="pSwapChain">スワップチェインへのポインタ</param>
            /// <returns>リソースの作成に成功したかどうか</returns>
            [[nodiscard]] HRESULT CreateRenderAndDepthResources(my::observer_ptr<ID3D11Device> pDevice, my::observer_ptr<IDXGISwapChain> pSwapChain)
            {
                // バックバッファから RTV を生成
                ComPtr<ID3D11Texture2D> pBackBuffer;
                HRESULT hr = pSwapChain->GetBuffer(0, IID_PPV_ARGS(pBackBuffer.GetAddressOf()));
                if (FAILED(hr))
                {
                    return hr;
                }

                hr = pDevice->CreateRenderTargetView(pBackBuffer.Get(), nullptr, g.pRenderTargetView.ReleaseAndGetAddressOf());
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

                hr = pDevice->CreateDepthStencilView(pDepthTexture.Get(), &dsvDesc, g.pDepthStencilView.ReleaseAndGetAddressOf());
                return hr;
            }

            /// <summary>
            /// 基準アスペクト比を維持したビューポートを計算する
            /// </summary>
            /// <param name="windowWidth">ウィンドウの幅</param>
            /// <param name="windowHeight">ウィンドウの高さ</param>
            D3D11_VIEWPORT CalculateViewport(int width, int height)
            {
                D3D11_VIEWPORT viewport {};

                if (width <= 0 || height <= 0 || g.targetAspect <= 0.0f)
                {
                    return viewport;
                }

                const float w = static_cast<float>(width);
                const float h = static_cast<float>(height);

                if (w / h > g.targetAspect)
                {
                    viewport.Height   = h;
                    viewport.Width    = h * g.targetAspect;
                    viewport.TopLeftX = (w - viewport.Width) * 0.5f;
                }
                else
                {
                    viewport.Width    = w;
                    viewport.Height   = w / g.targetAspect;
                    viewport.TopLeftY = (h - viewport.Height) * 0.5f;
                }

                viewport.MinDepth = 0.0f;
                viewport.MaxDepth = 1.0f;

                return viewport;
            }
        }  // namespace

        /// <summary>
        /// パイプラインの初期化
        /// </summary>
        bool InitializePipeline()
        {
            my::observer_ptr<ID3D11Device> pDevice         = GetDevice();
            my::observer_ptr<ID3D11DeviceContext> pContext = GetDeviceContext();
            my::observer_ptr<IDXGISwapChain> pSwapChain    = GetSwapChain();

            // レンダーターゲット・デプスステンシル生成
            HRESULT hr = CreateRenderAndDepthResources(pDevice, pSwapChain);
            if (FAILED(hr))
            {
                System::Debug::Logger::ErrorToMessageBox("Failed to create render and depth resources: " + std::to_string(hr));
                return false;
            }

            // ビューポート設定
            const int width  = static_cast<int>(Window::GetWidth());
            const int height = static_cast<int>(Window::GetHeight());

            if (width <= 0 || height <= 0)
            {
                return false;
            }

            // 初期サイズの比率を保存し、リサイズ時も維持する。
            g.targetAspect = static_cast<float>(width) / static_cast<float>(height);

            g.viewport = CalculateViewport(width, height);
            pContext->RSSetViewports(1, &g.viewport);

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

            hr = pDevice->CreateBlendState(&blendDesc, g.pBlendStates[0].GetAddressOf());
            if (FAILED(hr))
            {
                System::Debug::Logger::ErrorToMessageBox("Failed to create blend state: " + std::to_string(hr));
                return false;
            }

            // BS_ALPHABLEND
            blendDesc.RenderTarget[0].BlendEnable = TRUE;
            hr                                    = pDevice->CreateBlendState(&blendDesc, g.pBlendStates[1].GetAddressOf());
            if (FAILED(hr))
            {
                System::Debug::Logger::ErrorToMessageBox("Failed to create blend state: " + std::to_string(hr));
                return false;
            }

            // BS_ADDITIVE
            blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
            hr                                  = pDevice->CreateBlendState(&blendDesc, g.pBlendStates[2].GetAddressOf());
            if (FAILED(hr))
            {
                System::Debug::Logger::ErrorToMessageBox("Failed to create blend state: " + std::to_string(hr));
                return false;
            }

            // BS_SUBTRACTION
            blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_REV_SUBTRACT;
            hr                                = pDevice->CreateBlendState(&blendDesc, g.pBlendStates[3].GetAddressOf());
            if (FAILED(hr))
            {
                System::Debug::Logger::ErrorToMessageBox("Failed to create blend state: " + std::to_string(hr));
                return false;
            }

            // Alpha To Coverage 用ブレンドステート
            D3D11_BLEND_DESC atcDesc {};
            atcDesc.AlphaToCoverageEnable  = TRUE;
            atcDesc.IndependentBlendEnable = FALSE;

            auto& rt                 = atcDesc.RenderTarget[0];
            rt.BlendEnable           = FALSE;
            rt.SrcBlend              = D3D11_BLEND_ONE;
            rt.DestBlend             = D3D11_BLEND_ZERO;
            rt.BlendOp               = D3D11_BLEND_OP_ADD;
            rt.SrcBlendAlpha         = D3D11_BLEND_ONE;
            rt.DestBlendAlpha        = D3D11_BLEND_ZERO;
            rt.BlendOpAlpha          = D3D11_BLEND_OP_ADD;
            rt.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

            hr = pDevice->CreateBlendState(&atcDesc, g.pBlendStateATC.ReleaseAndGetAddressOf());

            if (FAILED(hr))
            {
                System::Debug::Logger::ErrorToMessageBox("Failed to create alpha-to-coverage blend state: " + std::to_string(hr));
                return false;
            }

            SetBlendState(BlendState::BS_ALPHABLEND);

            // デプスステンシルステート（深度有効）
            D3D11_DEPTH_STENCIL_DESC depthStencilDesc {};
            depthStencilDesc.DepthEnable    = TRUE;
            depthStencilDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
            depthStencilDesc.DepthFunc      = D3D11_COMPARISON_LESS_EQUAL;
            depthStencilDesc.StencilEnable  = FALSE;

            hr = pDevice->CreateDepthStencilState(&depthStencilDesc, g.pDepthStateEnable.GetAddressOf());
            if (FAILED(hr))
            {
                System::Debug::Logger::ErrorToMessageBox("Failed to create depth stencil state: " + std::to_string(hr));
                return false;
            }

            // 深度判定は行うが、背景などは深度を書き込まない。
            depthStencilDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
            hr                              = pDevice->CreateDepthStencilState(&depthStencilDesc, g.pDepthStateReadOnly.GetAddressOf());
            if (FAILED(hr))
            {
                System::Debug::Logger::ErrorToMessageBox("Failed to create read-only depth state");
                return false;
            }

            D3D11_RASTERIZER_DESC doubleSidedDesc {};
            doubleSidedDesc.FillMode        = D3D11_FILL_SOLID;
            doubleSidedDesc.CullMode        = D3D11_CULL_NONE;
            doubleSidedDesc.DepthClipEnable = TRUE;
            hr                              = pDevice->CreateRasterizerState(&doubleSidedDesc, g.pRasterizerDoubleSided.GetAddressOf());
            if (FAILED(hr))
            {
                System::Debug::Logger::ErrorToMessageBox("Failed to create double-sided rasterizer state");
                return false;
            }

            // デプスステンシルステート（深度無効）
            depthStencilDesc.DepthEnable    = FALSE;
            depthStencilDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
            hr                              = pDevice->CreateDepthStencilState(&depthStencilDesc, g.pDepthStateDisable.GetAddressOf());
            if (FAILED(hr))
            {
                System::Debug::Logger::ErrorToMessageBox("Failed to create depth stencil state: " + std::to_string(hr));
                return false;
            }

            pContext->OMSetDepthStencilState(g.pDepthStateEnable.Get(), 0);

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
                System::Debug::Logger::ErrorToMessageBox("Failed to create sampler state: " + std::to_string(hr));
                return false;
            }

            pContext->PSSetSamplers(0, 1, pSamplerState.GetAddressOf());

            // ウィンドウのリサイズ時に呼び出されるコールバックを設定
            Window::SetResizeCallback(
                [](uint32_t width, uint32_t height)
                {
                    const HRESULT hr = Resize(static_cast<int>(width), static_cast<int>(height));

                    if (FAILED(hr))
                    {
                        System::Debug::Logger::ErrorToMessageBox("Failed to resize render resources: " + std::to_string(hr));
                    }
                });

            return true;
        }

        /// <summary>
        /// パイプラインの終了処理
        /// </summary>
        void FinalizePipeline()
        {
            Window::SetResizeCallback({});

            g.pRenderTargetView.Reset();
            g.pDepthStencilView.Reset();
            g.pDepthStateEnable.Reset();
            g.pDepthStateDisable.Reset();
            g.pDepthStateReadOnly.Reset();
            g.pRasterizerDoubleSided.Reset();
            for (auto& blendState : g.pBlendStates)
            {
                blendState.Reset();
            }
            g.pBlendStateATC.Reset();

            g.viewport     = {};
            g.targetAspect = 0.0f;
        }

        /// <summary>
        /// 描画前の処理
        /// </summary>
        void Begin()
        {
            my::observer_ptr<ID3D11DeviceContext> pContext = GetDeviceContext();

            float clearColor[4] = {0.00f, 0.00f, 0.00f, 1.0f};

            ResetRenderTarget();
            pContext->ClearRenderTargetView(g.pRenderTargetView.Get(), clearColor);
            pContext->ClearDepthStencilView(g.pDepthStencilView.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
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
        /// <returns>更新に成功したかどうか</returns>
        HRESULT Resize(int width, int height)
        {
            if (width <= 0 || height <= 0)
            {
                return S_FALSE;
            }

            const auto pDevice    = GetDevice();
            const auto pContext   = GetDeviceContext();
            const auto pSwapChain = GetSwapChain();

            // ウィンドウ生成中など、描画側の初期化前は処理しない。
            if (!pDevice || !pContext || !pSwapChain || g.targetAspect <= 0.0f)
            {
                return S_FALSE;
            }

            // コンテキストが保持する描画先の参照も解除する。
            pContext->OMSetRenderTargets(0, nullptr, nullptr);

            g.pRenderTargetView.Reset();
            g.pDepthStencilView.Reset();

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

            g.viewport = CalculateViewport(width, height);
            pContext->RSSetViewports(1, &g.viewport);

            ResetRenderTarget();

            return S_OK;
        }

        /// <summary>
        /// ビューポートを取得する
        /// </summary>
        /// <returns>現在のビューポート</returns>
        D3D11_VIEWPORT GetViewport()
        {
            return g.viewport;
        }

        /// <summary>
        /// 深度テストの有効・無効を切り替える
        /// </summary>
        /// <param name="enable">有効にするかどうか</param>
        void SetDepthEnable(bool enable)
        {
            ID3D11DepthStencilState* pState = enable ? g.pDepthStateEnable.Get() : g.pDepthStateDisable.Get();
            GetDeviceContext()->OMSetDepthStencilState(pState, 0);
        }

        /// <summary>
        /// ATC ブレンドステートの切り替え
        /// </summary>
        /// <param name="enable">有効にするかどうか</param>
        void SetATCEnable(bool enable)
        {
            const my::observer_ptr<float> pBlendFactor = nullptr;
            UINT sampleMask                            = 0xffffffff;

            ID3D11BlendState* pState = enable ? g.pBlendStateATC.Get() : g.pBlendStates[0].Get();
            GetDeviceContext()->OMSetBlendState(pState, pBlendFactor.get(), sampleMask);
        }

        /// <summary>
        /// ブレンドステートの設定
        /// </summary>
        /// <param name="state">設定するブレンドステート</param>
        void SetBlendState(BlendState state)
        {
            if (state >= BlendState::BS_NONE && state < BlendState::MAX_BLENDSTATE)
            {
                size_t index = static_cast<size_t>(state);
                GetDeviceContext()->OMSetBlendState(g.pBlendStates[index].Get(), nullptr, 0xffffffff);
            }
        }

        /// <summary>
        /// カリングの有効・無効を切り替える
        /// </summary>
        /// <param name="enable">有効にするかどうか</param>
        void SetCullingEnable(bool enable)
        {
            D3D11_RASTERIZER_DESC rasterizerDesc {};
            rasterizerDesc.FillMode              = D3D11_FILL_SOLID;
            rasterizerDesc.CullMode              = enable ? D3D11_CULL_BACK : D3D11_CULL_NONE;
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
        /// 深度読み取り専用状態を設定する
        /// </summary>
        void SetDepthReadOnly()
        {
            GetDeviceContext()->OMSetDepthStencilState(g.pDepthStateReadOnly.Get(), 0);
        }

        /// <summary>
        /// 両面描画状態を設定する
        /// </summary>
        void SetDoubleSided()
        {
            GetDeviceContext()->RSSetState(g.pRasterizerDoubleSided.Get());
        }

        /// <summary>
        /// 任意のレンダーターゲットに切り替える
        /// </summary>
        /// <param name="pRTV">設定するレンダーターゲットビュー</param>
        /// <param name="pDSV">設定するデプスステンシルビュー</param>
        void SetRenderTarget(my::observer_ptr<ID3D11RenderTargetView> pRTV, my::observer_ptr<ID3D11DepthStencilView> pDSV)
        {
            ID3D11RenderTargetView* rtv = pRTV.get();
            GetDeviceContext()->OMSetRenderTargets(1, &rtv, pDSV.get());
        }

        /// <summary>
        /// バックバッファに戻す
        /// </summary>
        void ResetRenderTarget()
        {
            GetDeviceContext()->OMSetRenderTargets(1, g.pRenderTargetView.GetAddressOf(), g.pDepthStencilView.Get());
        }
    }  // namespace Render
}  // namespace System