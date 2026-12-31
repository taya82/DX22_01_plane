//インクルード=================================================
#include "Renderer.h"

#include <array>
#include <cmath>
#include <external/ImGui/imgui.h>
#include <external/ImGui/imgui_impl_dx11.h>
#include <external/ImGui/imgui_impl_win32.h>
#include <limits>
#include <utility>
#include <vector>

#include "Engine/System/Debug/Logger.h"

namespace System
{
    namespace UI
    {
        namespace
        {
            using PanelMap = std::unordered_map<PanelName, PanelDrawFunction>;

            /// <summary>
            /// 登録されたフォントを表す構造体
            /// </summary>
            struct RegisteredFont
            {
                std::vector<FontSource> sources;
                float baseSize;
                ImFont* font   = nullptr;
                bool attempted = false;
            };

            /// <summary>
            /// UIリソースをまとめた構造体
            /// </summary>
            struct UIResource
            {
                PanelMap panels;
                std::vector<PanelDrawFunction> panelSnapshot;
                bool initialized    = false;
                bool resetFrameTime = false;
                std::unordered_map<std::string, RegisteredFont> fonts;
            } g;

            /// <summary>
            /// 保留中のフォントを読み込む
            /// </summary>
            void LoadPendingFonts()
            {
                for (auto& [name, entry] : g.fonts)
                {
                    if (entry.attempted)
                    {
                        continue;
                    }

                    entry.attempted = true;
                    bool filesExist = true;
                    for (const auto& source : entry.sources)
                    {
                        const DWORD attributes = GetFileAttributesA(source.path.c_str());
                        filesExist &= attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY);
                    }

                    if (!filesExist)
                    {
                        Debug::Logger::Warn("UI font files missing: ", name);
                        continue;
                    }

                    ImFont* mergedFont = nullptr;
                    for (const auto& source : entry.sources)
                    {
                        ImFontConfig config;
                        config.ExtraSizeScale     = source.sizeScale;
                        config.GlyphExcludeRanges = source.excludedRanges.empty() ? nullptr : source.excludedRanges.data();
                        config.MergeMode          = mergedFont != nullptr;
                        config.DstFont            = mergedFont;

                        ImFont* loaded = ImGui::GetIO().Fonts->AddFontFromFileTTF(source.path.c_str(), entry.baseSize, &config);

                        if (!loaded)
                        {
                            mergedFont = nullptr;
                            Debug::Logger::Warn("UI font load failed: ", name);
                            break;
                        }

                        mergedFont = loaded;
                    }

                    entry.font = mergedFont;
                }
            }
        }  // namespace

        /// <summary>
        /// ImGuiとDirectX11・Win32バックエンドを初期化する
        /// </summary>
        /// <param name="hWnd">ウィンドウハンドル</param>
        /// <param name="pDevice">DirectX11デバイス</param>
        /// <param name="pContext">DirectX11デバイスコンテキスト</param>
        /// <returns>初期化に成功したかどうか</returns>
        bool Initialize(HWND hWnd, my::observer_ptr<ID3D11Device> pDevice, my::observer_ptr<ID3D11DeviceContext> pContext)
        {
            if (g.initialized)
            {
                return true;
            }

            g.panels.reserve(20);

            IMGUI_CHECKVERSION();
            if (!ImGui::CreateContext())
            {
                return false;
            }
            ImGuiIO& io = ImGui::GetIO();

            io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
            io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
            io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
            io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
            io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;  // ゲームウィンドウのカーソルを維持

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

            g.initialized = ImGui_ImplWin32_Init(hWnd) && ImGui_ImplDX11_Init(pDevice.get(), pContext.get());
            return g.initialized;
        }

        /// <summary>
        /// ImGuiバックエンドとコンテキストを終了し、登録済みパネルを破棄する
        /// </summary>
        void Shutdown()
        {
            g.panels.clear();
            g.panelSnapshot = {};

            // 初期化が途中で失敗した場合も、作成されたバックエンドだけを終了する
            if (ImGui::GetCurrentContext())
            {
                const ImGuiIO& io = ImGui::GetIO();
                if (io.BackendRendererUserData)
                {
                    ImGui_ImplDX11_Shutdown();
                }
                if (io.BackendPlatformUserData)
                {
                    ImGui_ImplWin32_Shutdown();
                }
                ImGui::DestroyContext();
            }

            g.fonts.clear();
            g.initialized    = false;
            g.resetFrameTime = false;
        }

        /// <summary>
        /// ImGuiのビューポートに対応するウィンドウか判定する
        /// </summary>
        /// <param name="hWnd">ウィンドウハンドル</param>
        /// <returns>ImGuiのビューポートかどうか</returns>
        bool IsViewportWindow(HWND hWnd)
        {
            return g.initialized && hWnd != nullptr && ImGui::FindViewportByPlatformHandle(hWnd) != nullptr;
        }

        /// <summary>
        /// ImGuiのマウス入力の有効・無効を切り替える
        /// </summary>
        /// <param name="enabled">マウス入力を有効にするかどうか</param>
        void SetMouseInputEnabled(bool enabled)
        {
            if (!g.initialized)
            {
                return;
            }

            ImGuiIO& io = ImGui::GetIO();
            if (enabled)
            {
                io.ConfigFlags &= ~ImGuiConfigFlags_NoMouse;
            }
            else
            {
                io.ConfigFlags |= ImGuiConfigFlags_NoMouse;
            }
        }

        /// <summary>
        /// 復帰時にImGuiの経過時間から停止時間を除外する
        /// </summary>
        void ResetFrameTime()
        {
            g.resetFrameTime = true;
        }

        /// <summary>
        /// ImGuiフレームを開始し、登録されたゲームUIとデバッグUIを描画する
        /// </summary>
        void Render()
        {
            if (!g.initialized)
            {
                return;
            }

            LoadPendingFonts();
            ImGui_ImplDX11_NewFrame();
            ImGui_ImplWin32_NewFrame();

            // Win32側で計測した停止時間を上書きする。ImGuiのデルタタイムには正の値が必要。
            ImGuiIO& io = ImGui::GetIO();
            if (g.resetFrameTime)
            {
                io.DeltaTime     = std::numeric_limits<float>::epsilon();
                g.resetFrameTime = false;
            }
            ImGui::NewFrame();

            // NoMouseでも残るクリックやドラッグの状態を、パネルの入力判定前に解除する
            if (io.ConfigFlags & ImGuiConfigFlags_NoMouse)
            {
                // 同じ位置でのクリックから操作を再開できるように座標は保持する
                const ImVec2 mousePosition = io.MousePos;
                io.ClearInputMouse();
                io.MousePos = mousePosition;
            }

            // 画面端へのドッキングを受け付け、中央のゲーム描画とマウス操作は透過する。
            ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);

            // 登録・解除・描画はメインスレッド専用。コールバック内の一覧変更に備えてコピーする。
            auto& snapshot = g.panelSnapshot;
            snapshot.clear();
            snapshot.reserve(g.panels.size());
            for (const auto& [name, drawFunction] : g.panels)
            {
                snapshot.emplace_back(drawFunction);
            }

            for (auto& drawFunction : snapshot)
            {
                if (drawFunction)
                {
                    drawFunction();
                }
            }

            // 関数が捕捉した参照は次のフレームに持ち越さない。
            snapshot.clear();
            ImGui::Render();
            ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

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
        void RegisterPanel(PanelName name, PanelDrawFunction drawFunction)
        {
            if (name.empty() || !drawFunction)
            {
                return;
            }

            g.panels.insert_or_assign(std::move(name), std::move(drawFunction));
        }

        /// <summary>
        /// 名前に一致するImGuiパネルを登録解除する
        /// </summary>
        /// <param name="name">登録解除するパネルの名前</param>
        void UnregisterPanel(const PanelName& name)
        {
            g.panels.erase(name);
        }

        /// <summary>
        /// フォントを登録する
        /// </summary>
        /// <param name="name">フォントの名前</param>
        /// <param name="sources">フォントのソース</param>
        /// <param name="baseSize">フォントの基本サイズ</param>
        void RegisterFont(const std::string& name, std::vector<FontSource> sources, float baseSize)
        {
            if (name.empty() || sources.empty() || !std::isfinite(baseSize) || baseSize <= 0.0f || g.fonts.find(name) != g.fonts.end())
            {
                return;
            }

            for (auto& source : sources)
            {
                if (source.path.empty() || !std::isfinite(source.sizeScale) || source.sizeScale <= 0.0f || source.excludedRanges.size() % 2 != 0)
                {
                    return;
                }

                for (std::size_t i = 0; i < source.excludedRanges.size(); i += 2)
                {
                    if (source.excludedRanges[i] == 0 || source.excludedRanges[i] > source.excludedRanges[i + 1])
                    {
                        return;
                    }
                }

                if (!source.excludedRanges.empty())
                {
                    source.excludedRanges.push_back(0);
                }
            }

            g.fonts.emplace(name, RegisteredFont {std::move(sources), baseSize});
        }

        /// <summary>
        /// 名前に一致するフォントを取得する
        /// </summary>
        /// <param name="name">フォントの名前</param>
        /// <returns>フォントへのポインタ。見つからない場合はnullptr</returns>
        ImFont* GetFont(const std::string& name)
        {
            const auto found = g.fonts.find(name);
            return found != g.fonts.end() ? found->second.font : nullptr;
        }
    }  // namespace UI
}  // namespace System
