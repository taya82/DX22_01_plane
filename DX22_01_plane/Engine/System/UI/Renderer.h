#pragma once

#include <Windows.h>
#include <d3d11.h>

#include <external/ImGui/imgui.h>
#include <functional>
#include <mutex>
#include <my/observer_ptr.h>
#include <string>
#include <unordered_map>
#include <vector>

namespace System
{
    namespace UI
    {
        using PanelName         = std::string;
        using PanelDrawFunction = std::function<void(void)>;

        /// <summary>
        /// フォントのソースを表す構造体
        /// </summary>
        struct FontSource
        {
            std::string path;
            float sizeScale = 1.0f;
            // 範囲の始端・終端の組。終端の0は登録時に追加する。
            std::vector<ImWchar> excludedRanges;
        };

        // ImGuiとDirectX11・Win32バックエンドを初期化する
        [[nodiscard]] bool Initialize(HWND hWnd, my::observer_ptr<ID3D11Device> pDevice, my::observer_ptr<ID3D11DeviceContext> pContext);
        void Shutdown();

        // ImGuiの入力制御
        [[nodiscard]] bool IsViewportWindow(HWND hWnd);
        void SetMouseInputEnabled(bool enabled);

        // フレーム処理
        void ResetFrameTime();
        void Render();

        // パネルの登録・解除
        void RegisterPanel(PanelName name, PanelDrawFunction drawFunction);
        void UnregisterPanel(const PanelName& name);

        // フォントの登録・取得
        void RegisterFont(const std::string& name, std::vector<FontSource> sources, float baseSize = 16.0f);
        ImFont* GetFont(const std::string& name);
    }  // namespace UI
}  // namespace System
