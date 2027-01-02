#pragma once

#include <d3d11.h>

#include <optional>
#include <wrl/client.h>

namespace System
{
    namespace Render
    {
        enum class BlendState;

        /// <summary>
        /// 描画時に一時的に切り替える状態を定義する構造体
        /// </summary>
        struct RenderStateSettings
        {
            bool depthReadOnly = false;
            bool doubleSided   = false;
            std::optional<BlendState> blend;
        };

        /// <summary>
        /// 描画状態のオーバーライドをスコープ内で適用するクラス
        /// </summary>
        class RenderStateScope
        {
        public:
            explicit RenderStateScope(const RenderStateSettings& settings);
            ~RenderStateScope();
            RenderStateScope(const RenderStateScope&)            = delete;
            RenderStateScope& operator=(const RenderStateScope&) = delete;

        private:
            RenderStateSettings m_settings;
            Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_depth;
            Microsoft::WRL::ComPtr<ID3D11RasterizerState> m_rasterizer;
            UINT m_stencilRef = 0;
            Microsoft::WRL::ComPtr<ID3D11BlendState> m_blend;
            float m_blendFactors[4] {};
            UINT m_sampleMask = 0;
        };

    }  // namespace Render
}  // namespace System
