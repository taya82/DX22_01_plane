#pragma once

#define _CRT_SECURE_NO_WARNINGS

#include <my/observer_ptr.h>
#include <Windows.h>

struct D3D11_VIEWPORT;
struct ID3D11RenderTargetView;
struct ID3D11DepthStencilView;
enum D3D11_FILL_MODE;

namespace System
{
    namespace Render
    {
        // ブレンドステート
        enum class BlendState
        {
            BS_NONE,         // 半透明合成無し
            BS_ALPHABLEND,   // 半透明合成
            BS_ADDITIVE,     // 加算合成
            BS_SUBTRACTION,  // 減算合成

            MAX_BLENDSTATE
        };

        [[nodiscard]] bool InitializePipeline();
        void FinalizePipeline();

        void Begin();
        void End();

        HRESULT Resize(int width, int height);

        [[nodiscard]] D3D11_VIEWPORT GetViewport();

        // --- ステート切り替え ---

        void SetDepthEnable(bool enable);
        void SetATCEnable(bool enable);
        void SetBlendState(BlendState state);
        void SetCullingEnable(bool enable);
        void SetFillMode(D3D11_FILL_MODE FillMode);

        // --- レンダーターゲット切り替え ---

        void SetRenderTarget(my::observer_ptr<ID3D11RenderTargetView> pRTV,
                             my::observer_ptr<ID3D11DepthStencilView> pDSV);
        void ResetRenderTarget();
    }  // namespace Render
}  // namespace System