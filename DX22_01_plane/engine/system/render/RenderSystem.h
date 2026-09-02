#pragma once

#define _CRT_SECURE_NO_WARNINGS

#include <d3d11.h>

#include <array>
#include <io.h>
#include <locale.h>
#include <mutex>
#include <my/observer_ptr.h>
#include <wrl/client.h>

#include "engine/common/NonCopyable.h"

//外部ライブラリ
#pragma comment(lib, "directxtk.lib")
#pragma comment(lib, "d3d11.lib")

using Microsoft::WRL::ComPtr;

namespace System
{
    namespace Render
    {
        /// <summary>
        /// ゲーム全体の描画システムを司るクラス
        /// </summary>
        class RenderSystem : private Common::NonCopyable
        {
        public:
            RenderSystem() = delete;

            [[nodiscard]] static bool BootDirectX();
            static void ShutdownDirectX();

            static void Present();

            [[nodiscard]] static HRESULT ResizeSwapChain(int width, int height);

        public:
            // --- ゲッター ---

            [[nodiscard]] static auto GetDevice() -> my::observer_ptr<ID3D11Device>
            {
                std::lock_guard<std::recursive_mutex> lock(m_mtx);
                return m_pDevice.Get();
            }

            [[nodiscard]] static auto GetDeviceContext() -> my::observer_ptr<ID3D11DeviceContext>
            {
                std::lock_guard<std::recursive_mutex> lock(m_mtx);
                return m_pDeviceContext.Get();
            }

            [[nodiscard]] static auto GetSwapChain() -> my::observer_ptr<IDXGISwapChain>
            {
                std::lock_guard<std::recursive_mutex> lock(m_mtx);
                return m_pSwapChain.Get();
            }

        private:
            // Direct3Dのバージョン
            static inline D3D_FEATURE_LEVEL m_featureLevel = D3D_FEATURE_LEVEL_11_0;

            // --- デバイス・コンテキスト・スワップチェイン ---

            static inline ComPtr<ID3D11Device> m_pDevice;
            static inline ComPtr<ID3D11DeviceContext> m_pDeviceContext;
            static inline ComPtr<IDXGISwapChain> m_pSwapChain;

            static inline std::recursive_mutex m_mtx;
        };
    }  // namespace Render
}  // namespace System