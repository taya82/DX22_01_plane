#pragma once

#include <d3d11.h>
#include <windows.h>

#include <functional>
#include <mutex>
#include <my/observer_ptr.h>
#include <string>
#include <unordered_map>

namespace System
{
    namespace UI
    {
        using PanelName         = std::string;
        using PanelDrawFunction = std::function<void(void)>;

        // ImGuiとDirectX11・Win32バックエンドを初期化する
        void Initialize(HWND hWnd,
                        my::observer_ptr<ID3D11Device> pDevice,
                        my::observer_ptr<ID3D11DeviceContext> pContext);
        void Shutdown();

        // ImGuiの描画処理を呼び出す
        void Render();

        // パネルの登録・解除
        void RegisterPanel(PanelName name, PanelDrawFunction drawFunction);
        void UnregisterPanel(const PanelName& name);
    }  // namespace UI
}  // namespace System
