//インクルード=================================================
#include "ShadowMap.h"

#include <cmath>
#include <d3d11.h>
#include <memory>
#include <wrl/client.h>

#include "Device.h"
#include "engine/BufferWriter.h"
#include "engine/ShaderAsset.h"
#include "engine/ShaderType.h"
#include "engine/system/debug/Logger.h"

// API
#include "engine/api/ShaderManagerAPI.h"

namespace System
{
    namespace Render
    {
        namespace
        {
            using Microsoft::WRL::ComPtr;
            namespace Math = DirectX::SimpleMath;

            constexpr UINT Resolution = 1024;  // 深度テクスチャの一辺のピクセル数
            constexpr float Coverage  = 100.0f;  // 影を描画する範囲の幅・奥行き（ワールド座標）

            /// <summary>
            /// シャドウマップのシェーダー用定数バッファ
            /// </summary>
            struct ShadowData
            {
                // ShadowCommon.hlslのShadowBufferと同じ並び。行列は転置して渡す。
                Math::Matrix matrix;
                // x: 影の有効フラグ、y: 深度比較のバイアス、z: 影の濃さ、w: 未使用
                Math::Vector4 parameters {0, 0.0002f, 0.60f, 0};
            };
            static_assert(sizeof(ShadowData) == 80);

            /// <summary>
            /// 保存されたレンダリング状態
            /// </summary>
            struct SavedState
            {
                ComPtr<ID3D11RenderTargetView> target;
                ComPtr<ID3D11DepthStencilView> depth;
                ComPtr<ID3D11RasterizerState> rasterizer;
                ComPtr<ID3D11DepthStencilState> depthState;
                ComPtr<ID3D11BlendState> blend;
                ComPtr<ID3D11VertexShader> vs;
                ComPtr<ID3D11PixelShader> ps;
                ComPtr<ID3D11InputLayout> layout;
                ComPtr<ID3D11Buffer> buffer;
                D3D11_PRIMITIVE_TOPOLOGY topology {};
                D3D11_VIEWPORT viewports[16] {};
                UINT count   = 16;
                UINT stencil = 0;
                UINT mask    = 0;
                float factors[4] {};
            } saved;

            /// <summary>
            /// シャドウマップのリソース
            /// </summary>
            struct Resources
            {
                ComPtr<ID3D11Texture2D> texture;
                ComPtr<ID3D11DepthStencilView> depth;
                ComPtr<ID3D11ShaderResourceView> view;
                ComPtr<ID3D11SamplerState> sampler;
                ComPtr<ID3D11RasterizerState> rasterizer;
                ComPtr<ID3D11DepthStencilState> depthState;

                // シェーダーとその定数バッファの生成・管理はShaderManagerに任せる。
                std::shared_ptr<const Graphics::Assets::ShaderAsset> vs;

                Math::Matrix lightViewProjection;
                ShadowData data;

                bool attempted = false;  // 初期化に失敗しても毎フレーム再試行しない
                bool ready     = false;
            } g;

            /// <summary>
            /// シャドウマップを初期化する
            /// </summary>
            /// <returns>初期化に成功した場合はtrue、それ以外はfalse</returns>
            bool Initialize()
            {
                auto device = GetDevice();

                // 同じテクスチャを、影の生成時は深度書き込み用、通常描画時は読み取り用に使う。
                // 用途ごとにビューの型を変えるため、テクスチャ本体はTYPELESSにする。
                D3D11_TEXTURE2D_DESC texture {};
                texture.Width            = Resolution;
                texture.Height           = Resolution;
                texture.MipLevels        = 1;
                texture.ArraySize        = 1;
                texture.SampleDesc.Count = 1;
                texture.Format           = DXGI_FORMAT_R32_TYPELESS;
                texture.BindFlags        = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;

                if (FAILED(device->CreateTexture2D(&texture, nullptr, g.texture.GetAddressOf())))
                {
                    return false;
                }

                // 箱を描画し、上空から見た最も手前の深度を記録するためのビュー。
                D3D11_DEPTH_STENCIL_VIEW_DESC depth {};
                depth.Format        = DXGI_FORMAT_D32_FLOAT;
                depth.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
                if (FAILED(device->CreateDepthStencilView(g.texture.Get(), &depth, g.depth.GetAddressOf())))
                {
                    return false;
                }

                // 通常描画のピクセルシェーダーから、記録した深度を参照するためのビュー。
                D3D11_SHADER_RESOURCE_VIEW_DESC view {};
                view.Format             = DXGI_FORMAT_R32_FLOAT;
                view.ViewDimension      = D3D11_SRV_DIMENSION_TEXTURE2D;
                view.Texture2D.MipLevels = 1;
                if (FAILED(device->CreateShaderResourceView(g.texture.Get(), &view, g.view.GetAddressOf())))
                {
                    return false;
                }

                // 受光面の深度と記録済み深度を比較し、比較結果を線形補間する。
                // 範囲外の深度を1にして、マップの外側を遮蔽物として扱わない。
                D3D11_SAMPLER_DESC sampler {};
                sampler.Filter   = D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
                sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
                sampler.ComparisonFunc                                 = D3D11_COMPARISON_LESS_EQUAL;
                for (auto& value : sampler.BorderColor)
                {
                    value = 1;
                }
                sampler.MaxLOD = D3D11_FLOAT32_MAX;
                if (FAILED(device->CreateSamplerState(&sampler, g.sampler.GetAddressOf())))
                {
                    return false;
                }

                // 箱の両面を描く。深度バイアスで、深度精度による影のちらつきを抑える。
                D3D11_RASTERIZER_DESC rasterizer {};
                rasterizer.FillMode             = D3D11_FILL_SOLID;
                rasterizer.CullMode             = D3D11_CULL_NONE;
                rasterizer.DepthClipEnable      = TRUE;
                rasterizer.DepthBias            = 100;
                rasterizer.SlopeScaledDepthBias = 1;
                if (FAILED(device->CreateRasterizerState(&rasterizer, g.rasterizer.GetAddressOf())))
                {
                    return false;
                }

                // 深度の読み書きを有効にし、手前の箱の面を残す。
                D3D11_DEPTH_STENCIL_DESC state {};
                state.DepthEnable    = TRUE;
                state.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
                state.DepthFunc      = D3D11_COMPARISON_LESS_EQUAL;
                if (FAILED(device->CreateDepthStencilState(&state, g.depthState.GetAddressOf())))
                {
                    return false;
                }

                // SV_VertexIDから単位箱を生成するVS。ProxyBufferも読み込み時に生成される。
                g.vs = API::Shader().Load(Graphics::Assets::ShaderType::Vertex,
                                         "assets/shader/vs/VS_ShadowProxy.hlsl");
                return g.vs != nullptr;
            }
        }  // namespace

        /// <summary>
        /// シャドウマップを無効にする
        /// </summary>
        void DisableShadowMap()
        {
            // 前のカメラ・シーンの影を、以降の通常描画で使用しないようにする。
            g.data.parameters.x = 0;
            Graphics::Resources::BufferWriter::WriteBuffer("ShadowBuffer", g.data);

            // 同じテクスチャを深度描画先にできるよう、読み取り側のバインドも外す。
            ID3D11ShaderResourceView* empty = nullptr;
            GetDeviceContext()->PSSetShaderResources(1, 1, &empty);
        }

        /// <summary>
        /// 描画状態を保存し、箱の深度を描画する準備をする
        /// </summary>
        /// <param name="focus">フォーカスする位置</param>
        /// <returns>trueの場合のみDrawShadowBoxとEndShadowMapを呼ぶ</returns>
        bool BeginShadowMap(const Math::Vector3& focus)
        {
            DisableShadowMap();

            // 不正な座標からビュー行列を作らない。
            if (!std::isfinite(focus.LengthSquared()))
            {
                return false;
            }

            // 初めて影が必要になった時点でリソースを用意する。
            if (!g.attempted)
            {
                g.attempted = true;
                g.ready     = Initialize();
                if (!g.ready)
                {
                    Debug::Logger::Error("Proxy shadow initialization failed; shadows disabled.");
                }
            }
            if (!g.ready)
            {
                return false;
            }

            // 中心を深度マップの1ピクセル相当の間隔に揃え、移動時の影の揺れを抑える。
            auto center       = focus;
            const float texel = Coverage / Resolution;
            center.x          = std::floor(center.x / texel) * texel;
            center.z          = std::floor(center.z / texel) * texel;
            // 距離感を示すため、照明方向とは独立して真上から正射影する。
            // 視線と平行にならないよう、カメラの上方向にはZ軸を使う。
            const Math::Matrix view =
                DirectX::XMMatrixLookAtLH(center + Math::Vector3(0, 100, 0), center, Math::Vector3::UnitZ);
            const Math::Matrix projection = DirectX::XMMatrixOrthographicLH(Coverage, Coverage, 0.1f, 200);
            g.lightViewProjection         = view * projection;
            g.data.matrix                 = g.lightViewProjection.Transpose();

            auto context = GetDeviceContext();

            // 影の描画で変更する状態だけを保存し、EndShadowMapで通常描画へ戻す。
            // VSのb0は、影用のProxyBufferで上書きされるため保存が必要。
            context->OMGetRenderTargets(1, saved.target.GetAddressOf(), saved.depth.GetAddressOf());
            context->RSGetState(saved.rasterizer.GetAddressOf());
            context->OMGetDepthStencilState(saved.depthState.GetAddressOf(), &saved.stencil);
            context->OMGetBlendState(saved.blend.GetAddressOf(), saved.factors, &saved.mask);
            context->VSGetShader(saved.vs.GetAddressOf(), nullptr, nullptr);
            context->PSGetShader(saved.ps.GetAddressOf(), nullptr, nullptr);
            context->IAGetInputLayout(saved.layout.GetAddressOf());
            context->IAGetPrimitiveTopology(&saved.topology);
            context->VSGetConstantBuffers(0, 1, saved.buffer.GetAddressOf());
            context->RSGetViewports(&saved.count, saved.viewports);

            // 色は出力せず、深度だけを書き込む。毎回クリアして前の影を残さない。
            context->OMSetRenderTargets(0, nullptr, g.depth.Get());
            context->ClearDepthStencilView(g.depth.Get(), D3D11_CLEAR_DEPTH, 1, 0);

            const D3D11_VIEWPORT viewport {0, 0, float(Resolution), float(Resolution), 0, 1};
            context->RSSetViewports(1, &viewport);
            context->RSSetState(g.rasterizer.Get());
            context->OMSetDepthStencilState(g.depthState.Get(), 0);
            context->OMSetBlendState(nullptr, nullptr, 0xffffffff);

            // BindでVS・入力レイアウト・定数バッファを設定する。
            // 単位箱はVSで生成するので頂点入力は不要。深度のみのためPSも使用しない。
            API::Shader().Bind(g.vs);
            context->PSSetShader(nullptr, nullptr, 0);
            context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            return true;
        }

        /// <summary>
        /// シャドウボックスを描画する
        /// </summary>
        /// <param name="world">単位箱をメッシュのBoundsに合わせて配置するワールド行列</param>
        void DrawShadowBox(const Math::Matrix& world)
        {
            // 単位箱から影用のクリップ座標までの変換を、HLSL用に転置して渡す。
            const auto matrix = (world * g.lightViewProjection).Transpose();
            Graphics::Resources::BufferWriter::WriteBuffer("ProxyBuffer", matrix);

            // 6面 × 2三角形 × 3頂点。詳細モデルやタイヤの変形は描画しない。
            auto context = GetDeviceContext();
            context->Draw(36, 0);
        }

        /// <summary>
        /// 通常描画の状態を復元し、生成した深度マップを受光用に設定する
        /// </summary>
        void EndShadowMap()
        {
            auto context = GetDeviceContext();

            // 深度描画先を外してから、同じテクスチャを読み取り用に切り替える。
            context->OMSetRenderTargets(1, saved.target.GetAddressOf(), saved.depth.Get());
            context->RSSetViewports(saved.count, saved.viewports);
            context->RSSetState(saved.rasterizer.Get());
            context->OMSetDepthStencilState(saved.depthState.Get(), saved.stencil);
            context->OMSetBlendState(saved.blend.Get(), saved.factors, saved.mask);
            context->VSSetShader(saved.vs.Get(), nullptr, 0);
            context->PSSetShader(saved.ps.Get(), nullptr, 0);
            context->IASetInputLayout(saved.layout.Get());
            context->IASetPrimitiveTopology(saved.topology);
            context->VSSetConstantBuffers(0, 1, saved.buffer.GetAddressOf());

            // 保存時に取得したCOM参照を解放し、次回の保存用に初期化する。
            saved = SavedState {};

            // ShadowCommon.hlslのt1・s1に深度マップと比較サンプラーを設定する。
            context->PSSetShaderResources(1, 1, g.view.GetAddressOf());
            context->PSSetSamplers(1, 1, g.sampler.GetAddressOf());

            g.data.parameters.x = 1;
            Graphics::Resources::BufferWriter::WriteBuffer("ShadowBuffer", g.data);
        }

        /// <summary>
        /// シャドウマップのリソースを解放する（ShaderManagerとDirectXの終了前に呼ぶ）
        /// </summary>
        void FinalizeShadowMap()
        {
            // デバイスコンテキストが保持している読み取り用リソースの参照を外す。
            ID3D11ShaderResourceView* empty = nullptr;
            ID3D11SamplerState* sampler     = nullptr;
            GetDeviceContext()->PSSetShaderResources(1, 1, &empty);
            GetDeviceContext()->PSSetSamplers(1, 1, &sampler);

            // シェーダーを含む所有リソースを解放し、初期化フラグも元に戻す。
            saved = SavedState {};
            g     = Resources {};
        }
    }  // namespace Render
}  // namespace System
