//インクルード=================================================
#include "PostProcess.h"
#include "Engine/System/Render/GPUProfiler.h"

#include <wrl/client.h>

#include "Device.h"
#include "Engine/API/ShaderManagerAPI.h"
#include "Engine/Graphics/Assets/AssetLoader.h"
#include "Engine/Graphics/Assets/Shader.h"
#include "Engine/Graphics/Assets/ShaderType.h"
#include "Engine/Graphics/Resources/BufferWriter.h"
#include "Engine/System/Debug/Logger.h"
#include "Pipeline.h"

namespace System
{
    namespace Render
    {
        namespace
        {
            using Microsoft::WRL::ComPtr;

            /// <summary>
            /// ポストプロセスに使うリソースをまとめた構造体
            /// </summary>
            struct Resources
            {
                std::shared_ptr<const Graphics::Assets::Shader> vs;
                std::shared_ptr<const Graphics::Assets::Shader> ps;
                ComPtr<ID3D11Texture2D> color;
                ComPtr<ID3D11ShaderResourceView> view;
                UINT width            = 0;
                UINT height           = 0;
                bool shadersRequested = false;
            } g;

            /// <summary>
            /// <para>ポストプロセス用のシェーダーを初回に読み込み、描画先のサイズに合わせて</para>
            /// <para>コピー用テクスチャとシェーダーリソースビューを用意する。</para>
            /// </summary>
            /// <param name="source">コピー元となる描画先テクスチャの記述子。</param>
            /// <returns>シェーダーとシェーダーリソースビューが使用可能なら true、それ以外は false。</returns>
            bool Prepare(const D3D11_TEXTURE2D_DESC& source)
            {
                // 初回のみ、ポストプロセス用の頂点シェーダーとピクセルシェーダーを要求する。
                if (!g.shadersRequested)
                {
                    g.shadersRequested = true;
                    g.vs               = Graphics::Assets::LoadShader(Graphics::Assets::ShaderType::Vertex, "Assets/Shader/VS/VS_PostProcess.hlsl");
                    g.ps               = Graphics::Assets::LoadShader(Graphics::Assets::ShaderType::Pixel, "Assets/Shader/PS/PS_PostProcess.hlsl");
                }

                if (!g.vs || !g.ps)
                {
                    return false;
                }

                // 描画先のサイズが変わったときだけ、退避用テクスチャとビューを作り直す。
                if (g.width != source.Width || g.height != source.Height)
                {
                    g.width  = source.Width;
                    g.height = source.Height;

                    g.view.Reset();
                    g.color.Reset();

                    // コピー元のサイズとフォーマットを引き継ぎ、シェーダーから読み取れるようにする。
                    auto desc      = source;
                    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
                    desc.MiscFlags = 0;

                    const auto device = GetDevice();
                    if (FAILED(device->CreateTexture2D(&desc, nullptr, g.color.GetAddressOf()))
                        || FAILED(device->CreateShaderResourceView(g.color.Get(), nullptr, g.view.GetAddressOf())))
                    {
                        Debug::Logger::Error("Failed to create post-process texture.");
                    }
                }

                return g.view.Get() != nullptr;
            }
        }  // namespace

        /// <summary>
        /// 現在の描画結果を一時テクスチャにコピーし、ラジアルブラーとブルームをまとめて適用する。
        /// </summary>
        /// <param name="blurWidth">ラジアルブラーの幅。0 以下の場合はラジアルブラーを無効にする。</param>
        /// <param name="bloomEnabled">明るい部分の光を周囲ににじませる場合は true。</param>
        void ApplyPostProcess(float blurWidth, bool bloomEnabled)
        {
            if (!(blurWidth > 0.0f) && !bloomEnabled)
            {
                return;
            }

            const auto context = GetDeviceContext();

            // 現在の描画先と、描画後に再設定する深度ステンシルビューを取得する。
            ComPtr<ID3D11RenderTargetView> target;
            ComPtr<ID3D11DepthStencilView> depth;
            context->OMGetRenderTargets(1, target.GetAddressOf(), depth.GetAddressOf());

            if (!target)
            {
                return;
            }

            // 描画先のテクスチャを取得し、その記述子を使ってコピー先を準備する。
            ComPtr<ID3D11Resource> source;
            target->GetResource(source.GetAddressOf());

            ComPtr<ID3D11Texture2D> texture;
            if (FAILED(source.As(&texture)))
            {
                return;
            }

            D3D11_TEXTURE2D_DESC desc {};
            texture->GetDesc(&desc);

            if (!Prepare(desc))
            {
                return;
            }

            // 描画先を一度外し、ポストプロセス適用前の色を読み取り用テクスチャに退避する。
            PROFILE_GPU(PostProcess);
            PROFILE_COUNT(bloom |= bloomEnabled);
            PROFILE_COUNT(blur |= blurWidth > 0.0f);
            context->OMSetRenderTargets(0, nullptr, nullptr);
            context->CopyResource(g.color.Get(), texture.Get());

            // 深度バッファを外したまま、元の描画先に色だけを書き戻す。
            context->OMSetRenderTargets(1, target.GetAddressOf(), nullptr);

            // ポストプロセス適用後に復元するシェーダーと、PS のスロット 0 のバインド状態を保存する。
            ComPtr<ID3D11VertexShader> vs;
            ComPtr<ID3D11PixelShader> ps;
            ComPtr<ID3D11Buffer> buffer;
            ComPtr<ID3D11ShaderResourceView> view;

            context->VSGetShader(vs.GetAddressOf(), nullptr, nullptr);
            context->PSGetShader(ps.GetAddressOf(), nullptr, nullptr);
            context->PSGetConstantBuffers(0, 1, buffer.GetAddressOf());
            context->PSGetShaderResources(0, 1, view.GetAddressOf());

            // 頂点入力、ラスタライザー、ブレンドの各設定も保存する。
            ComPtr<ID3D11InputLayout> layout;
            D3D11_PRIMITIVE_TOPOLOGY topology {};
            ComPtr<ID3D11RasterizerState> rasterizer;
            ComPtr<ID3D11BlendState> blend;
            float factors[4] {};
            UINT mask = 0;

            context->IAGetInputLayout(layout.GetAddressOf());
            context->IAGetPrimitiveTopology(&topology);
            context->RSGetState(rasterizer.GetAddressOf());
            context->OMGetBlendState(blend.GetAddressOf(), factors, &mask);

            // ビューポートの幅・高さとブラー幅、ブルームの有効状態を定数バッファに書き込む。
            const auto viewport       = GetViewport();
            const float parameters[4] = {viewport.Width, viewport.Height, blurWidth, bloomEnabled ? 1.0f : 0.0f};
            Graphics::Resources::BufferWriter::WriteBuffer("PostProcessBuffer", parameters);

            // 退避した描画結果をピクセルシェーダーの入力にする。
            API::Shader().Bind(g.vs);
            API::Shader().Bind(g.ps);
            context->PSSetShaderResources(0, 1, g.view.GetAddressOf());

            // 現在のビューポートを覆う三角形を 1 枚描画する。
            context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            context->RSSetState(nullptr);
            context->OMSetBlendState(nullptr, nullptr, 0xffffffff);
            PROFILE_COUNT(draws++);
            context->Draw(3, 0);

            // 元のシェーダーと、PS のスロット 0 にバインドされていたリソースを戻す。
            context->PSSetShaderResources(0, 1, view.GetAddressOf());
            context->PSSetConstantBuffers(0, 1, buffer.GetAddressOf());
            context->VSSetShader(vs.Get(), nullptr, 0);
            context->PSSetShader(ps.Get(), nullptr, 0);

            // 後続の描画に備えて、頂点入力、描画ステート、深度ステンシルビューを復元する。
            context->IASetInputLayout(layout.Get());
            context->IASetPrimitiveTopology(topology);
            context->RSSetState(rasterizer.Get());
            context->OMSetBlendState(blend.Get(), factors, mask);
            context->OMSetRenderTargets(1, target.GetAddressOf(), depth.Get());
        }

        /// <summary>
        /// 終了処理
        /// </summary>
        void FinalizePostProcess()
        {
            g = Resources {};
        }
    }  // namespace Render
}  // namespace System
