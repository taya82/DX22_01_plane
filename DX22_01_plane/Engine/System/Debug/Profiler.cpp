//インクルード=================================================
#include "Profiler.h"

#ifdef ENABLE_PROFILER
    #include <algorithm>
    #include <cassert>
    #include <filesystem>
    #include <format>
    #include <fstream>
    #include <functional>
    #include <iomanip>
    #include <locale>
    #include <numeric>
    #include <stdexcept>
    #include <utility>
    #include <vector>

    #include "Engine/System/Render/GPUProfiler.h"
    #include "Engine/System/UI/Renderer.h"
    #include "ProfilerPanel.h"

namespace System
{
    namespace Debug
    {
        namespace Profiler
        {
            namespace
            {
                /// <summary>
                /// 計測中のフレームと記録済みの履歴を管理する構造体
                /// </summary>
                struct ProfilerData
                {
                    Registry registry;
                    bool registrationClosed = false;
                    std::array<Frame, Capacity> history;
                    std::size_t frameCount    = 0;
                    std::uint64_t lastFrameID = 0;

                    Frame currentFrame;
                    CPUScope* pActiveScope = nullptr;
                    bool paused            = false;
                    bool resetRequested    = false;
                } g;

                /// <summary>
                /// 初期化前に限り計測項目の登録を許可する内部関数
                /// </summary>
                /// <returns>計測項目の登録先への参照</returns>
                Registry& GetMutableRegistry()
                {
                    if (g.registrationClosed)
                    {
                        throw std::logic_error("Profiler items must be registered before initialization.");
                    }
                    return g.registry;
                }
            }  // namespace

            /// <summary>
            /// 組み込みの計測項目をID順に登録する
            /// </summary>
            Registry::Registry()
            {
                constexpr std::array builtInCPUNames {"Update", "FixedUpdate", "Physics", "Render", "UI", "Present", "Wait"};
                constexpr std::array builtInGPUNames {"Shadow", "PostProcess"};
                static_assert(builtInCPUNames.size() == static_cast<std::size_t>(CPU::BuiltInCount) && builtInCPUNames.size() <= MaxCPUItems);
                static_assert(builtInGPUNames.size() == static_cast<std::size_t>(GPU::BuiltInCount) && builtInGPUNames.size() <= MaxGPUItems);

                cpuNames.assign(builtInCPUNames.begin(), builtInCPUNames.end());
                gpuNames.assign(builtInGPUNames.begin(), builtInGPUNames.end());
            }

            /// <summary>
            /// CPUの計測区間を登録する
            /// </summary>
            /// <param name="name">パネルとCSVで使用する項目名</param>
            /// <returns>計測区間のID</returns>
            CPU RegisterCPU(std::string name)
            {
                auto& cpuNames = GetMutableRegistry().cpuNames;
                if (cpuNames.size() >= MaxCPUItems || name.empty() || std::ranges::contains(cpuNames, name))
                {
                    throw std::invalid_argument("Cannot register CPU profiler item: " + name);
                }

                cpuNames.push_back(std::move(name));
                return static_cast<CPU>(cpuNames.size() - 1);
            }

            /// <summary>
            /// GPUの描画処理を登録する
            /// </summary>
            /// <param name="name">パネルとCSVで使用する項目名</param>
            /// <returns>描画処理のID</returns>
            GPU RegisterGPU(std::string name)
            {
                auto& gpuNames = GetMutableRegistry().gpuNames;
                if (gpuNames.size() >= MaxGPUItems || name.empty() || std::ranges::contains(gpuNames, name))
                {
                    throw std::invalid_argument("Cannot register GPU profiler item: " + name);
                }

                gpuNames.push_back(std::move(name));
                return static_cast<GPU>(gpuNames.size() - 1);
            }

            /// <summary>
            /// フレームごとに記録するカウンターを登録する
            /// </summary>
            /// <param name="info">カウンターの表示と記録の設定</param>
            /// <returns>カウンターのID</returns>
            CounterID RegisterCounter(CounterInfo info)
            {
                auto& counters = GetMutableRegistry().counters;
                if (counters.size() >= MaxCounters || info.name.empty() || info.csvName.empty()
                    || std::ranges::contains(counters, info.csvName, &CounterInfo::csvName))
                {
                    throw std::invalid_argument("Cannot register profiler counter: " + info.csvName);
                }

                counters.push_back(std::move(info));
                return static_cast<CounterID>(counters.size() - 1);
            }

            /// <summary>
            /// メインスレッドで計測した処理時間を合計する
            /// </summary>
            /// <returns>画面の提示とFPS調整の待機を除いた処理時間（ミリ秒）</returns>
            double Frame::WorkMs() const
            {
                double totalMs = 0.0;
                for (std::size_t i = 0; i < cpu.size(); ++i)
                {
                    const auto id = static_cast<CPU>(i);
                    if (id != CPU::Present && id != CPU::Wait)
                    {
                        totalMs += cpu[i];
                    }
                }
                return totalMs;
            }

            /// <summary>
            /// 親の計測区間を保存し、CPUの処理時間の計測を開始する
            /// </summary>
            /// <param name="id">計測する処理の種類</param>
            CPUScope::CPUScope(CPU id) :
                m_timeMs(g.currentFrame.cpu.at(static_cast<std::size_t>(id))),
                m_pParent(g.pActiveScope),
                m_startTime(Clock::now())
            {
                assert(static_cast<std::size_t>(id) < g.registry.cpuNames.size());
                g.pActiveScope = this;
            }

            /// <summary>
            /// 子の計測区間を除いた経過時間を記録し、親の計測に戻す
            /// </summary>
            CPUScope::~CPUScope()
            {
                const auto elapsed = Clock::now() - m_startTime;
                g.pActiveScope     = m_pParent;
                if (m_pParent != nullptr)
                {
                    m_pParent->m_childTime += elapsed;
                }

                // 子の時間を差し引き、同一フレームの複数ステップは加算する。
                m_timeMs += std::chrono::duration<double, std::milli>(elapsed - m_childTime).count();
            }

            /// <summary>
            /// 計測項目の登録を締め切り、GPU計測とパネルを初期化する
            /// </summary>
            void Initialize()
            {
                g.registrationClosed = true;
                g.paused             = false;
                Reset();
                Render::GPUProfiler::Initialize();
                UI::RegisterPanel("Performance Profiler", ProfilerPanel::Draw);
            }

            /// <summary>
            /// パネルの登録を解除し、GPU計測用のリソースを解放する
            /// </summary>
            void Shutdown()
            {
                UI::UnregisterPanel("Performance Profiler");
                Render::GPUProfiler::Shutdown();
            }

            /// <summary>
            /// 直前のフレームの計測結果を履歴に記録し、次のフレームの計測を開始する
            /// </summary>
            /// <param name="elapsedMs">前回のフレーム開始からの実経過時間（ミリ秒）</param>
            /// <param name="targetFPS">今回のフレームの目標FPS</param>
            void BeginFrame(double elapsedMs, float targetFPS)
            {
                if (g.resetRequested || (g.currentFrame.id != 0 && elapsedMs <= 0.0))
                {
                    // 破棄したフレームの GPU計測結果が後から届いてもIDは再利用しない。
                    if (g.currentFrame.id != 0)
                    {
                        g.lastFrameID = g.currentFrame.id;
                    }
                    g.frameCount     = 0;
                    g.resetRequested = false;
                }
                else if (g.currentFrame.id != 0 && elapsedMs > 0.0)
                {
                    g.currentFrame.elapsedMs                = elapsedMs;
                    g.history[g.currentFrame.id % Capacity] = g.currentFrame;
                    g.lastFrameID                           = g.currentFrame.id;
                    g.frameCount                            = std::min(g.frameCount + 1, Capacity);
                }

                // 一時停止中も発行済みの問い合わせを回収する。
                Render::GPUProfiler::Collect();

                g.currentFrame       = {};
                const auto& counters = g.registry.counters;
                for (std::size_t i = 0; i < counters.size(); ++i)
                {
                    g.currentFrame.counterValues[i] = counters[i].initialValue;
                }

                if (!g.paused)
                {
                    g.currentFrame.id        = g.lastFrameID + 1;
                    g.currentFrame.targetFPS = targetFPS;
                }
            }

            /// <summary>
            /// 記録中のフレームに対してシーン描画のGPU計測を開始する
            /// </summary>
            void BeginScene()
            {
                if (g.currentFrame.id != 0)
                {
                    Render::GPUProfiler::BeginScene(g.currentFrame);
                }
            }

            /// <summary>
            /// シーン描画のGPU計測を終了する
            /// </summary>
            void EndScene()
            {
                Render::GPUProfiler::EndScene();
            }

            /// <summary>
            /// 取得したGPUの計測結果を対応するフレームの履歴に反映する
            /// </summary>
            /// <param name="id">計測したフレームのID</param>
            /// <param name="result">GPUの計測結果</param>
            void AcceptGPU(std::uint64_t id, const GPUResult& result)
            {
                // リセット直前の計測や、すでにリングから外れたフレームは反映しない。
                if (id <= g.lastFrameID && g.lastFrameID - id < g.frameCount)
                {
                    g.history[id % Capacity].gpu = result;
                }
            }

            /// <summary>
            /// 次のフレーム開始時に計測履歴を初期化するよう予約する
            /// </summary>
            void Reset()
            {
                g.resetRequested = true;
            }

            /// <summary>
            /// フレームの記録を一時停止または再開する
            /// </summary>
            /// <param name="paused">一時停止する場合はtrue</param>
            void SetPaused(bool paused)
            {
                g.paused = paused;
            }

            /// <summary>
            /// フレームの記録が一時停止中かどうかを取得する
            /// </summary>
            /// <returns>一時停止中の場合はtrue</returns>
            bool IsPaused()
            {
                return g.paused;
            }

            /// <summary>
            /// 起動時に登録した計測項目を取得する
            /// </summary>
            /// <returns>計測項目の登録情報への参照</returns>
            const Registry& GetRegistry()
            {
                return g.registry;
            }

            /// <summary>
            /// 計測中のフレームのカウンターを取得する
            /// </summary>
            /// <returns>描画や物理演算の回数を記録するカウンターへの参照</returns>
            Counters& Counts()
            {
                return g.currentFrame.counters;
            }

            /// <summary>
            /// 計測中のフレームの指定したカウンターを取得する
            /// </summary>
            /// <param name="id">登録時に取得したカウンターのID</param>
            /// <returns>カウンターの値への参照</returns>
            std::int64_t& Counter(CounterID id)
            {
                const auto index = static_cast<std::size_t>(id);
                assert(index < g.registry.counters.size());
                return g.currentFrame.counterValues.at(index);
            }

            /// <summary>
            /// 計測履歴に含まれるフレーム数を取得する
            /// </summary>
            /// <returns>記録済みのフレーム数</returns>
            std::size_t Size()
            {
                return g.frameCount;
            }

            /// <summary>
            /// 指定した位置のフレームの計測結果を取得する
            /// </summary>
            /// <param name="index">最も古いフレームを0とする履歴の添字</param>
            /// <returns>指定したフレームの計測結果への参照</returns>
            const Frame& At(std::size_t index)
            {
                assert(index < g.frameCount);
                return g.history[(g.lastFrameID - g.frameCount + 1 + index) % Capacity];
            }

            /// <summary>
            /// 計測履歴からFPSとフレーム時間の統計を求める
            /// </summary>
            /// <param name="spikeMs">スパイクと判定するフレーム時間のしきい値（ミリ秒）</param>
            /// <returns>履歴全体の集計結果</returns>
            Statistics Summarize(double spikeMs)
            {
                Statistics stats;
                if (g.frameCount == 0)
                {
                    return stats;
                }

                std::array<double, Capacity> times;
                for (std::size_t i = 0; i < g.frameCount; ++i)
                {
                    times[i] = At(i).elapsedMs;
                    if (times[i] > spikeMs)
                    {
                        ++stats.spikes;
                    }
                }

                // 時間の長い順に並べ、対象フレームの合計時間からFPSを求める。
                std::sort(times.begin(), times.begin() + g.frameCount, std::greater<>());
                const auto calculateFPS = [&times](std::size_t frameCount)
                {
                    return 1000.0 * frameCount / std::accumulate(times.begin(), times.begin() + frameCount, 0.0);
                };

                // 1%と0.1%の対象件数は切り上げ、履歴が少ない場合も最低1件を使う。
                stats.averageFPS = calculateFPS(g.frameCount);
                stats.low1       = calculateFPS((g.frameCount + 99) / 100);
                stats.low01      = calculateFPS((g.frameCount + 999) / 1000);
                stats.p99Ms      = times[g.frameCount / 100];
                stats.worstMs    = times[0];
                return stats;
            }

            /// <summary>
            /// 非同期保存用に計測履歴を古い順にコピーする
            /// </summary>
            /// <returns>保存する計測項目とフレームの一覧</returns>
            Recording Snapshot()
            {
                Recording recording {g.registry, {}};
                recording.frames.reserve(g.frameCount);
                for (std::size_t i = 0; i < g.frameCount; ++i)
                {
                    recording.frames.push_back(At(i));
                }
                return recording;
            }

            /// <summary>
            /// ワーカースレッドで計測履歴をCSVファイルに保存する
            /// </summary>
            /// <param name="recording">保存要求時にコピーした計測項目と履歴</param>
            /// <returns>保存したファイルの相対パス。保存に失敗した場合は空文字列</returns>
            std::string ExportCSV(Recording recording)
            {
                std::error_code errorCode;
                std::filesystem::create_directories("Logs", errorCode);
                if (errorCode)
                {
                    return {};
                }

                const auto stamp = std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now());
                const auto path  = std::format("Logs/profile_{:%Y%m%d_%H%M%S}.csv", stamp);
                std::ofstream file(path, std::ios::out | std::ios::noreplace);
                file.imbue(std::locale::classic());
                file << std::fixed << std::setprecision(5);

                // パネルと同じ順にCPUとGPUの計測項目を出力する。
                const auto& cpuNames    = recording.registry.cpuNames;
                const auto& gpuNames    = recording.registry.gpuNames;
                const auto& counterInfo = recording.registry.counters;
                file << "frame,frame_ms,fps,target_fps,cpu_work_ms";
                for (const auto& name : cpuNames)
                {
                    file << ",cpu_" << name << "_ms";
                }
                file << ",gpu_state,gpu_scene_ms";
                for (const auto& name : gpuNames)
                {
                    file << ",gpu_" << name << "_ms";
                }
                file << ",ia_vertices,ia_primitives,draws,fixed_steps,physics_steps,sweeps";
                for (const auto& info : counterInfo)
                {
                    file << ',' << info.csvName;
                }
                file << ",bloom,blur,physics_fetch_ms,gpu_dynamics,vsync,fps_limit_enabled\n";

                for (const Frame& frame : recording.frames)
                {
                    file << frame.id << ',' << frame.elapsedMs << ',' << 1000.0 / frame.elapsedMs << ',' << frame.targetFPS << ',' << frame.WorkMs();
                    for (std::size_t i = 0; i < cpuNames.size(); ++i)
                    {
                        file << ',' << frame.cpu[i];
                    }

                    // 取得できなかったGPUの計測値は、処理時間が0の区間と区別するため空欄にする。
                    const auto& gpu = frame.gpu;
                    file << ',' << StateName[static_cast<std::size_t>(gpu.state)];
                    if (gpu.state == GPUState::Ready)
                    {
                        file << ',' << gpu.totalMs;
                        for (std::size_t i = 0; i < gpuNames.size(); ++i)
                        {
                            file << ',' << gpu.ms[i];
                        }
                    }
                    else
                    {
                        file << std::string(gpuNames.size() + 1, ',');
                    }
                    if (gpu.hasStats)
                    {
                        file << ',' << gpu.vertices << ',' << gpu.primitives;
                    }
                    else
                    {
                        file << ",,";
                    }

                    const auto& counters = frame.counters;
                    file << ',' << counters.draws << ',' << counters.fixedSteps << ',' << counters.physicsSteps << ',' << counters.sweeps;
                    for (std::size_t i = 0; i < counterInfo.size(); ++i)
                    {
                        file << ',' << frame.counterValues[i];
                    }
                    file << ',' << counters.bloom << ',' << counters.blur << ',' << counters.fetchMs << ',' << counters.gpuDynamics << ','
                         << counters.vSync << ',' << counters.frameLimitEnabled << '\n';
                }

                file.close();
                return file ? path : std::string {};
            }
        }  // namespace Profiler
    }  // namespace Debug
}  // namespace System
#endif  // ENABLE_PROFILER
