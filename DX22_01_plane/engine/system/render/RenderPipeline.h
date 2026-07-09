#pragma once

#pragma once

#define _CRT_SECURE_NO_WARNINGS

#include <d3d11.h>

#include <array>
#include <mutex>
#include <my/observer_ptr.h>
#include <wrl/client.h>

#include "engine/common/NonCopyable.h"

using Microsoft::WRL::ComPtr;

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

        /// <summary>
        /// 描画パイプラインの構成を管理するクラス
        /// RT・デプスバッファ・各種ステートの初期化・切り替えを担う
        /// </summary>
        class RenderPipeline : private Common::NonCopyable
        {
        private:
            using BlendStateArray =
                std::array<ComPtr<ID3D11BlendState>, static_cast<size_t>(BlendState::MAX_BLENDSTATE)>;

        private:
            // レンダーターゲット・デプスステンシル
            static inline ComPtr<ID3D11RenderTargetView> m_pRenderTargetView;
            static inline ComPtr<ID3D11DepthStencilView> m_pDepthStencilView;

            // デプスステンシルステート
            static inline ComPtr<ID3D11DepthStencilState> m_pDepthStateEnable;
            static inline ComPtr<ID3D11DepthStencilState> m_pDepthStateDisable;

            // ブレンドステート配列
            static inline BlendStateArray m_pBlendState;
            // ATC 用ブレンドステート
            static inline ComPtr<ID3D11BlendState> m_pBlendStateATC;

            static inline std::recursive_mutex m_mtx;

        private:
            [[nodiscard]] static HRESULT CreateRenderAndDepthResources(my::observer_ptr<ID3D11Device> pDevice,
                                                                       my::observer_ptr<IDXGISwapChain> pSwapChain);

        public:
            RenderPipeline() = delete;

            [[nodiscard]] static bool ConstructionPipeline();
            static void FinalizePipeline();

            static void Begin();
            static void End();

            static HRESULT Resize(int width, int height, D3D11_VIEWPORT vi);

        public:
            // --- ステート切り替え ---

            static void SetDepthEnable(bool enable);
            static void SetATCEnable(bool enable);
            static void SetBlendState(BlendState state);
            static void DisableCulling(bool cullflag = false);
            static void SetFillMode(D3D11_FILL_MODE FillMode);

            // --- レンダーターゲット切り替え ---

            static void SetRenderTarget(my::observer_ptr<ID3D11RenderTargetView> pRTV,
                                        my::observer_ptr<ID3D11DepthStencilView> pDSV);
            static void ResetRenderTarget();
        };
    }  // namespace Render
}  // namespace System