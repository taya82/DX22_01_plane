#pragma once

#define _CRT_SECURE_NO_WARNINGS

#include <array>
#include <io.h>
#include <locale.h>
#include <mutex>
#include <my/observer_ptr.h>
#include <wrl/client.h>

struct ID3D11Device;
struct ID3D11DeviceContext;
struct IDXGISwapChain;

namespace System
{
    namespace Render
    {
        [[nodiscard]] bool BootDirectX();
        void ShutdownDirectX();

        // スワップチェインのバッファを画面に表示する
        void Present();

        // スワップチェインのバッファサイズを変更する
        [[nodiscard]] HRESULT ResizeSwapChain(int width, int height);

        // --- ゲッター ---

        [[nodiscard]] auto GetDevice() -> my::observer_ptr<ID3D11Device>;

        [[nodiscard]] auto GetDeviceContext() -> my::observer_ptr<ID3D11DeviceContext>;

        [[nodiscard]] auto GetSwapChain() -> my::observer_ptr<IDXGISwapChain>;
    }  // namespace Render
}  // namespace System