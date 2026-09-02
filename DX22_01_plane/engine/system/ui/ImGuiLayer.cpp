//インクルード=================================================
#include "ImGuiLayer.h"

#include <array>
#include <external/ImGui/imgui.h>
#include <external/ImGui/imgui_impl_dx11.h>
#include <external/ImGui/imgui_impl_win32.h>
#include <utility>
#include <vector>

namespace System
{
    namespace UI
    {
        /// <summary>
        /// ImGuiとDirectX11・Win32バックエンドを初期化する
        /// </summary>
        /// <param name="hWnd">ウィンドウハンドル</param>
        /// <param name="pDevice">DirectX11デバイス</param>
        /// <param name="pContext">DirectX11デバイスコンテキスト</param>
        void ImGuiLayer::Initialize(HWND hWnd,
                                    my::observer_ptr<ID3D11Device> pDevice,
                                    my::observer_ptr<ID3D11DeviceContext> pContext)
        {
            if (s_initialized)
            {
                return;
            }

            {
                std::lock_guard<std::mutex> lock(s_mutex);
                s_panels.reserve(20);
            }

            IMGUI_CHECKVERSION();
            ImGui::CreateContext();
            ImGuiIO& io = ImGui::GetIO();

            io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
            io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
            io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
            io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

            // ImGuiの標準フォントは日本語を含まないため、Windows標準の日本語フォントを使用する。
            // PCによってインストール状況が異なるので、候補を上から順番に探す。
            bool japaneseFontLoaded = false;
            char windowsDirectory[MAX_PATH] {};
            if (GetWindowsDirectoryA(windowsDirectory, MAX_PATH) > 0)
            {
                const std::string fontDirectory = std::string(windowsDirectory) + "\\Fonts\\";
                constexpr std::array<const char*, 4> fontCandidates {
                    "meiryo.ttc",
                    "YuGothM.ttc",
                    "msgothic.ttc",
                    "NotoSansJP-VF.ttf",
                };

                for (const char* fileName : fontCandidates)
                {
                    const std::string fontPath = fontDirectory + fileName;
                    if (GetFileAttributesA(fontPath.c_str()) == INVALID_FILE_ATTRIBUTES)
                    {
                        continue;
                    }

                    // 現在のDX11バックエンドは必要な文字を動的に追加できるため、
                    // 固定の日本語文字範囲を指定せずフォント内の全文字を利用可能にする。
                    if (ImFont* font = io.Fonts->AddFontFromFileTTF(fontPath.c_str(), 16.0f))
                    {
                        io.FontDefault     = font;
                        japaneseFontLoaded = true;
                        break;
                    }
                }
            }

            // 日本語フォントが見つからない環境でも、ImGui自体は描画できる状態を維持する。
            if (!japaneseFontLoaded)
            {
                io.Fonts->AddFontDefault();
            }

            ImGui::StyleColorsDark();

            ImGui_ImplWin32_Init(hWnd);
            ImGui_ImplDX11_Init(pDevice.get(), pContext.get());
            s_initialized = true;
        }

        /// <summary>
        /// ImGuiバックエンドとコンテキストを終了し、登録済みパネルを破棄する
        /// </summary>
        void ImGuiLayer::Shutdown()
        {
            {
                std::lock_guard<std::mutex> lock(s_mutex);
                s_panels.clear();
            }

            if (!s_initialized)
            {
                return;
            }

            ImGui_ImplDX11_Shutdown();
            ImGui_ImplWin32_Shutdown();
            ImGui::DestroyContext();
            s_initialized = false;
        }

        /// <summary>
        /// ImGuiフレームを開始し、登録されたゲームUIとデバッグUIを描画する
        /// </summary>
        void ImGuiLayer::Render()
        {
            if (!s_initialized)
            {
                return;
            }

            ImGui_ImplDX11_NewFrame();
            ImGui_ImplWin32_NewFrame();
            ImGui::NewFrame();

            // パネル内から登録解除されても安全なよう、ロック中は描画関数のコピーだけを行う。
            std::vector<PanelDrawFunction> snapshot;
            {
                std::lock_guard<std::mutex> lock(s_mutex);
                snapshot.reserve(s_panels.size());
                for (const auto& [name, drawFunction] : s_panels)
                {
                    snapshot.emplace_back(drawFunction);
                }
            }

            for (auto& drawFunction : snapshot)
            {
                if (drawFunction)
                {
                    drawFunction();
                }
            }

            ImGui::Render();
            ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

            ImGuiIO& io = ImGui::GetIO();
            if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
            {
                ImGui::UpdatePlatformWindows();
                ImGui::RenderPlatformWindowsDefault();
            }
        }

        /// <summary>
        /// 毎フレーム呼び出すImGuiパネルの描画関数を登録する
        /// </summary>
        /// <param name="name">パネルの名前</param>
        /// <param name="drawFunction">パネルの描画関数</param>
        void ImGuiLayer::RegisterPanel(PanelName name, PanelDrawFunction drawFunction)
        {
            if (name.empty() || !drawFunction)
            {
                return;
            }

            std::lock_guard<std::mutex> lock(s_mutex);
            s_panels.insert_or_assign(std::move(name), std::move(drawFunction));
        }

        /// <summary>
        /// 名前に一致するImGuiパネルを登録解除する
        /// </summary>
        /// <param name="name">登録解除するパネルの名前</param>
        void ImGuiLayer::UnregisterPanel(const PanelName& name)
        {
            std::lock_guard<std::mutex> lock(s_mutex);
            s_panels.erase(name);
        }
    }  // namespace UI
}  // namespace System
