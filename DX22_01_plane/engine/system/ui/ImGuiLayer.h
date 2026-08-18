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
        /// <summary>
        /// ImGuiのバックエンド処理を包み、ゲームUIとデバッグUIを重ねて描画する共通レイヤー
        /// </summary>
        class ImGuiLayer
        {
        public:
            using PanelName         = std::string;
            using PanelDrawFunction = std::function<void(void)>;

        private:
            using PanelMap = std::unordered_map<PanelName, PanelDrawFunction>;

            static inline PanelMap s_panels;
            static inline std::mutex s_mutex;
            static inline bool s_initialized = false;

        public:
            ImGuiLayer() = delete;

            static void Initialize(HWND hWnd,
                                   my::observer_ptr<ID3D11Device> pDevice,
                                   my::observer_ptr<ID3D11DeviceContext> pContext);
            static void Shutdown();
            static void Render();

            static void RegisterPanel(PanelName name,
                                      PanelDrawFunction drawFunction);
            static void UnregisterPanel(const PanelName& name);
        };
    }  // namespace UI
}  // namespace System
