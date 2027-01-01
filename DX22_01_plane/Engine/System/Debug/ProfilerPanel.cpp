//インクルード=================================================
#include "ProfilerPanel.h"

#ifdef ENABLE_PROFILER
    #include <algorithm>
    #include <cfloat>
    #include <chrono>
    #include <exception>
    #include <external/ImGui/imgui.h>
    #include <future>
    #include <span>

    #include "Engine/API/TimerAPI.h"
    #include "Engine/System/Render/Device.h"
    #include "Profiler.h"

namespace System
{
    namespace Debug
    {
        namespace ProfilerPanel
        {
            namespace
            {
                constexpr ImVec4 Cyan {0.32f, 0.83f, 0.94f, 1.0f};
                constexpr ImVec4 Green {0.38f, 0.86f, 0.65f, 1.0f};
                constexpr ImVec4 Orange {1.0f, 0.66f, 0.28f, 1.0f};

                constexpr int ExportWaitFrames   = 30;   // CSV保存前にGPUの計測結果を待つ最大フレーム数
                constexpr double RefreshInterval = 0.5;  // 統計の更新間隔（秒）

                /// <summary>
                /// 計測パネルの表示状態とCSVの保存状況を保持する構造体
                /// </summary>
                struct PanelState
                {
                    bool visible                  = false;
                    float spikeMs                 = 16.67f;
                    std::uint64_t selectedFrameID = 0;

                    // 統計の表示
                    Profiler::Statistics stats;
                    double nextRefreshTime           = 0.0;
                    std::uint64_t lastSummaryFrameID = 0;

                    // CSVの保存
                    std::future<std::string> exportTask;
                    std::string message;
                    int remainingWaitFrames = 0;
                } g;

                /// <summary>
                /// 計測結果の保存を開始し、非同期処理が完了したら保存先を表示用に保持する内部関数
                /// </summary>
                void UpdateCSVExport()
                {
                    // 一時停止を反映した後、発行済みのGPU計測が完了するまでフレームをまたいで待つ。
                    if (g.remainingWaitFrames > 0)
                    {
                        --g.remainingWaitFrames;
                        for (std::size_t i = Profiler::Size(); i > 0 && g.remainingWaitFrames > 0; --i)
                        {
                            if (Profiler::At(i - 1).gpu.state == Profiler::GPUState::Pending)
                            {
                                return;
                            }
                        }

                        // 記録の再開後も保存内容が変わらないように、履歴をコピーして渡す。
                        g.remainingWaitFrames = 0;
                        try
                        {
                            g.exportTask = std::async(std::launch::async, Profiler::ExportCSV, Profiler::Snapshot());
                        }
                        catch (const std::exception&)
                        {
                            g.message = "Could not start CSV export";
                        }
                    }

                    if (g.exportTask.valid() && g.exportTask.wait_for(std::chrono::seconds(0)) == std::future_status::ready)
                    {
                        try
                        {
                            g.message = g.exportTask.get();
                            if (g.message.empty())
                            {
                                g.message = "Could not write CSV to Logs";
                            }
                        }
                        catch (const std::exception&)
                        {
                            g.message = "CSV export failed";
                        }
                    }
                }

                /// <summary>
                /// 記録の一時停止、履歴の初期化、CSV保存の操作ボタンを描画する内部関数
                /// </summary>
                void DrawControls()
                {
                    ImGui::BeginDisabled(g.remainingWaitFrames != 0);
                    if (ImGui::Button(Profiler::IsPaused() ? "Resume" : "Pause"))
                    {
                        Profiler::SetPaused(!Profiler::IsPaused());
                        g.nextRefreshTime = 0.0;
                        g.selectedFrameID = 0;
                    }

                    ImGui::SameLine();
                    if (ImGui::Button("Reset"))
                    {
                        Profiler::Reset();
                        g.nextRefreshTime = 0.0;
                        g.selectedFrameID = 0;
                        g.message.clear();
                    }

                    ImGui::SameLine();
                    ImGui::BeginDisabled(Profiler::Size() == 0 || g.exportTask.valid());
                    if (ImGui::Button("Export CSV"))
                    {
                        Profiler::SetPaused(true);
                        g.remainingWaitFrames = ExportWaitFrames;
                        g.nextRefreshTime     = 0.0;
                        g.message.clear();
                    }
                    ImGui::EndDisabled();
                    ImGui::EndDisabled();

                    ImGui::SameLine();
                    ImGui::TextColored(Profiler::IsPaused() ? Orange : Green,
                                       "%s   %zu / %zu",
                                       Profiler::IsPaused() ? "PAUSED" : "LIVE",
                                       Profiler::Size(),
                                       Profiler::Capacity);

                    bool vSync = Render::IsVSyncEnabled();
                    if (ImGui::Checkbox("VSync", &vSync))
                    {
                        Render::SetVSyncEnabled(vSync);
                    }
                    ImGui::SameLine();
                    bool limit = API::Timer().IsFrameLimitEnabled();
                    if (ImGui::Checkbox("FPS cap", &limit))
                    {
                        API::Timer().SetFrameLimitEnabled(limit);
                    }

                    if (g.remainingWaitFrames > 0 || g.exportTask.valid())
                    {
                        ImGui::TextDisabled("Saving to Logs...");
                    }
                    else if (!g.message.empty())
                    {
                        ImGui::TextDisabled("%s", g.message.c_str());
                    }
                }

                /// <summary>
                /// フレーム時間の履歴を描画し、クリックした位置のフレームを選択する内部関数
                /// </summary>
                /// <param name="targetFrameMs">目標FPSに対応する1フレームの時間（ミリ秒）</param>
                void DrawFrameTimeGraph(double targetFrameMs)
                {
                    const ImVec2 origin    = ImGui::GetCursorScreenPos();
                    const int width        = std::max(1, static_cast<int>(ImGui::GetContentRegionAvail().x));
                    constexpr float height = 83.0f;
                    ImGui::InvisibleButton("##history", ImVec2(static_cast<float>(width), height));
                    auto* pDrawList = ImGui::GetWindowDrawList();
                    pDrawList->AddRectFilled(origin, {origin.x + width, origin.y + height}, IM_COL32(16, 21, 29, 255), 3);

                    // ロード時に長いフレームがあっても、通常時の変動を読めるよう縦軸だけ制限する。
                    const double scale = std::max({targetFrameMs * 2, static_cast<double>(g.spikeMs), std::min(g.stats.worstMs, targetFrameMs * 5)});
                    const auto getPositionY = [&](double ms)
                    {
                        return origin.y + height - static_cast<float>(std::min(ms / scale, 1.0)) * height;
                    };

                    // グラフの横幅に履歴が収まらない場合は、各列で最も時間のかかったフレームを描画する。
                    const auto frameCount  = Profiler::Size();
                    const auto columnCount = std::min(frameCount, static_cast<std::size_t>(width));
                    for (std::size_t column = 0; column < columnCount; ++column)
                    {
                        const auto first = column * frameCount / columnCount;
                        const auto end   = (column + 1) * frameCount / columnCount;
                        auto peakIndex   = first;
                        for (auto i = first + 1; i < end; ++i)
                        {
                            if (Profiler::At(i).elapsedMs > Profiler::At(peakIndex).elapsedMs)
                            {
                                peakIndex = i;
                            }
                        }

                        const Profiler::Frame& frame = Profiler::At(peakIndex);
                        const float left             = origin.x + static_cast<float>(column * width / columnCount);
                        const float right            = origin.x + static_cast<float>((column + 1) * width / columnCount);
                        const auto color             = frame.elapsedMs > g.spikeMs ? Orange : Cyan;
                        pDrawList->AddRectFilled({left, getPositionY(frame.elapsedMs)}, {right, origin.y + height}, ImGui::GetColorU32(color));
                        if (g.selectedFrameID >= Profiler::At(first).id && g.selectedFrameID <= Profiler::At(end - 1).id)
                        {
                            pDrawList->AddLine({left, origin.y}, {left, origin.y + height}, IM_COL32_WHITE, 2);
                        }

                        const float mouseX = ImGui::GetMousePos().x;
                        if (ImGui::IsItemHovered() && left <= mouseX && mouseX < right)
                        {
                            ImGui::SetTooltip("#%llu   %.2f ms   %.1f FPS\nClick to pause and inspect",
                                              frame.id,
                                              frame.elapsedMs,
                                              1000.0 / frame.elapsedMs);
                            if (ImGui::IsItemClicked())
                            {
                                Profiler::SetPaused(true);
                                g.selectedFrameID = frame.id;
                                g.nextRefreshTime = 0.0;
                            }
                        }
                    }

                    // 目標FPSに対応するフレーム時間を白線で示す。
                    pDrawList->AddLine({origin.x, getPositionY(targetFrameMs)},
                                       {origin.x + width, getPositionY(targetFrameMs)},
                                       IM_COL32(255, 255, 255, 175));
                }

                /// <summary>
                /// 計測項目ごとの処理時間を数値と棒グラフで表示する内部関数
                /// </summary>
                /// <param name="names">項目名の配列</param>
                /// <param name="times">各項目の処理時間（ミリ秒）</param>
                /// <param name="targetFrameMs">棒グラフの基準となる1フレームの時間（ミリ秒）</param>
                /// <param name="color">処理時間が基準を超えていない場合の表示色</param>
                void DrawTimeBars(std::span<const std::string> names, std::span<const double> times, double targetFrameMs, ImVec4 color)
                {
                    for (std::size_t i = 0; i < names.size(); ++i)
                    {
                        ImGui::TextUnformatted(names[i].c_str());
                        ImGui::SameLine(108);
                        ImGui::Text("%.2f", times[i]);
                        ImGui::SameLine(165);
                        ImGui::PushStyleColor(ImGuiCol_PlotHistogram, times[i] > targetFrameMs ? Orange : color);
                        ImGui::ProgressBar(static_cast<float>(times[i] / targetFrameMs), {-1, ImGui::GetTextLineHeight()}, "");
                        ImGui::PopStyleColor();
                    }
                }

                /// <summary>
                /// 登録されたカウンターを指定の単位で表示する内部関数
                /// </summary>
                /// <param name="frame">表示するフレームの計測結果</param>
                void DrawCounters(const Profiler::Frame& frame)
                {
                    const auto& counters = Profiler::GetRegistry().counters;
                    if (counters.empty())
                    {
                        return;
                    }

                    ImGui::SeparatorText("Counters");
                    if (ImGui::BeginTable("Counters", 3, ImGuiTableFlags_SizingStretchSame))
                    {
                        for (std::size_t i = 0; i < counters.size(); ++i)
                        {
                            ImGui::TableNextColumn();
                            const auto& info = counters[i];
                            const auto value = frame.counterValues[i];
                            const char* name = info.name.c_str();
                            const auto color = info.highlightPositive && value > 0 ? Orange : ImGui::GetStyleColorVec4(ImGuiCol_Text);
                            if (info.initialValue < 0 && value == info.initialValue)
                            {
                                ImGui::Text("%s -", name);
                                continue;
                            }

                            switch (info.format)
                            {
                                case Profiler::CounterFormat::Integer:
                                    ImGui::TextColored(color, "%s %lld", name, static_cast<long long>(value));
                                    break;
                                case Profiler::CounterFormat::KiB:
                                    ImGui::TextColored(color, "%s %.1f KiB", name, value / 1024.0);
                                    break;
                                case Profiler::CounterFormat::MiB:
                                    ImGui::TextColored(color, "%s %.2f MiB", name, value / 1048576.0);
                                    break;
                            }
                        }
                        ImGui::EndTable();
                    }
                }

                /// <summary>
                /// 指定したフレームのCPUとGPUの処理時間、各カウンターを表示する内部関数
                /// </summary>
                /// <param name="frame">表示するフレームの計測結果</param>
                void DrawFrameDetails(const Profiler::Frame& frame)
                {
                    const auto& registry       = Profiler::GetRegistry();
                    const auto& gpu            = frame.gpu;
                    const auto& counters       = frame.counters;
                    const double targetFrameMs = 1000.0 / frame.targetFPS;
                    ImGui::Text("#%llu  %.2f ms  %.1f FPS  Budget %.2f ms  VSync %s  Cap %s",
                                frame.id,
                                frame.elapsedMs,
                                1000.0 / frame.elapsedMs,
                                targetFrameMs,
                                counters.vSync ? "on" : "off",
                                counters.frameLimitEnabled ? "on" : "off");

                    if (ImGui::BeginTable("Timings", 2, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_SizingStretchSame))
                    {
                        ImGui::TableNextColumn();
                        ImGui::TextColored(Cyan, "CPU work   %.2f ms", frame.WorkMs());
                        DrawTimeBars(registry.cpuNames, frame.cpu, targetFrameMs, Cyan);

                        ImGui::TableNextColumn();
                        if (gpu.state == Profiler::GPUState::Ready)
                        {
                            ImGui::TextColored(Green, "GPU scene   %.2f ms", gpu.totalMs);
                            DrawTimeBars(registry.gpuNames, gpu.ms, targetFrameMs, Green);
                            if (gpu.hasStats)
                            {
                                ImGui::Text("IA vertices    %llu", gpu.vertices);
                                ImGui::Text("IA primitives  %llu", gpu.primitives);
                            }
                        }
                        else
                        {
                            ImGui::TextDisabled("GPU %s", Profiler::StateName[static_cast<std::size_t>(gpu.state)]);
                        }
                        ImGui::Text("Draw calls     %u", counters.draws);
                        ImGui::EndTable();
                    }

                    ImGui::SeparatorText("Frame details");
                    ImGui::Text("Fixed %u    Physics %u    Sweeps %u", counters.fixedSteps, counters.physicsSteps, counters.sweeps);

                    if (counters.physicsSteps > 0)
                    {
                        const double physicsMs = frame.cpu[static_cast<std::size_t>(Profiler::CPU::Physics)];
                        ImGui::Text("PhysX %s    %.2f ms/step    Fetch %.2f ms/frame",
                                    counters.gpuDynamics ? "GPU" : "CPU",
                                    physicsMs / counters.physicsSteps,
                                    counters.fetchMs);
                    }

                    ImGui::Text("Bloom %s    Radial blur %s", counters.bloom ? "on" : "off", counters.blur ? "on" : "off");
                    DrawCounters(frame);
                }

                /// <summary>
                /// 統計を一定間隔で更新し、履歴と選択中のフレームの詳細を描画する内部関数
                /// </summary>
                void DrawContent()
                {
                    DrawControls();
                    if (Profiler::Size() == 0)
                    {
                        ImGui::TextDisabled("No samples");
                        return;
                    }

                    const auto latestIndex  = Profiler::Size() - 1;
                    const auto& latestFrame = Profiler::At(latestIndex);
                    if (ImGui::GetTime() >= g.nextRefreshTime || (Profiler::IsPaused() && latestFrame.id != g.lastSummaryFrameID))
                    {
                        g.stats              = Profiler::Summarize(g.spikeMs);
                        g.lastSummaryFrameID = latestFrame.id;
                        g.nextRefreshTime    = ImGui::GetTime() + RefreshInterval;
                    }

                    ImGui::SeparatorText("Frame time");
                    ImGui::Text("FPS %.1f     Avg %.1f     1%% low %.1f     0.1%% low %.1f",
                                1000.0 / latestFrame.elapsedMs,
                                g.stats.averageFPS,
                                g.stats.low1,
                                g.stats.low01);
                    ImGui::Text("P99 %.2f ms     Worst %.2f ms     Target %.0f FPS", g.stats.p99Ms, g.stats.worstMs, latestFrame.targetFPS);
                    DrawFrameTimeGraph(1000.0 / latestFrame.targetFPS);

                    ImGui::SetNextItemWidth(95);
                    if (ImGui::DragFloat("Spike threshold", &g.spikeMs, 0.1f, 1.0f, 200.0f, "%.2f ms", ImGuiSliderFlags_AlwaysClamp))
                    {
                        g.nextRefreshTime = 0.0;
                    }
                    ImGui::SameLine();
                    ImGui::TextColored(g.stats.spikes > 0 ? Orange : Green, "%u spike%s", g.stats.spikes, g.stats.spikes == 1 ? "" : "s");

                    std::size_t index = latestIndex;
                    if (Profiler::IsPaused())
                    {
                        if (g.selectedFrameID >= Profiler::At(0).id && g.selectedFrameID <= latestFrame.id)
                        {
                            index = static_cast<std::size_t>(g.selectedFrameID - Profiler::At(0).id);
                        }
                        int offset = static_cast<int>(index);
                        if (ImGui::SliderInt("Frame", &offset, 0, static_cast<int>(latestIndex), "%d", ImGuiSliderFlags_AlwaysClamp))
                        {
                            index             = static_cast<std::size_t>(offset);
                            g.selectedFrameID = Profiler::At(index).id;
                        }
                    }
                    else
                    {
                        // GPUの結果を待っている間は、CPUとGPUの計測値を同じフレームから表示する。
                        while (index > 0 && latestIndex - index < 6 && Profiler::At(index).gpu.state == Profiler::GPUState::Pending)
                        {
                            --index;
                        }
                    }

                    ImGui::Separator();
                    DrawFrameDetails(Profiler::At(index));
                }
            }  // namespace

            /// <summary>
            /// CSVの保存状況を更新し、F3キーで計測パネルの表示を切り替える
            /// </summary>
            void Draw()
            {
                UpdateCSVExport();
                if (ImGui::IsKeyPressed(ImGuiKey_F3, false))
                {
                    g.visible         = !g.visible;
                    g.nextRefreshTime = 0.0;
                }

                if (!g.visible)
                {
                    return;
                }

                // 初回は画面の左上に余白を設ける。移動後はユーザーの配置を優先する。
                const ImGuiViewport* pViewport = ImGui::GetMainViewport();
                const float top                = std::clamp(pViewport->WorkSize.y - 622.0f, 0.0f, 88.0f);
                ImGui::SetNextWindowPos({pViewport->WorkPos.x + 14.0f, pViewport->WorkPos.y + top}, ImGuiCond_FirstUseEver);
                ImGui::SetNextWindowSize({510, 610}, ImGuiCond_FirstUseEver);
                ImGui::SetNextWindowSizeConstraints({510, 260}, {FLT_MAX, FLT_MAX});
                if (ImGui::Begin("Performance Profiler  [F3]", &g.visible))
                {
                    DrawContent();
                }
                ImGui::End();
            }
        }  // namespace ProfilerPanel
    }  // namespace Debug
}  // namespace System
#endif  // ENABLE_PROFILER
