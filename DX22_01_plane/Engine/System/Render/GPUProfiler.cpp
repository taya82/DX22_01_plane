//インクルード=================================================
#include "GPUProfiler.h"

#ifdef ENABLE_PROFILER
    #include <d3d11.h>

    #include <array>
    #include <cstdint>
    #include <wrl/client.h>

    #include "Device.h"

namespace System
{
    namespace Render
    {
        namespace GPUProfiler
        {
            namespace
            {
                using Query = Microsoft::WRL::ComPtr<ID3D11Query>;

                constexpr int MaxPasses          = 24;  // 1フレームで計測できる描画区間の最大数
                constexpr std::size_t FrameCount = 6;   // GPUの計測結果を待つ間に保持できるフレーム数

                /// <summary>
                /// 1フレーム分の計測用クエリと描画区間の対応を保持する構造体
                /// </summary>
                struct FrameQueries
                {
                    std::uint64_t frameID = 0;
                    Query disjoint;
                    Query pipeline;

                    // 先頭2件はシーン全体。以降は各パスの開始・終了を対で保持する。
                    std::array<Query, 2 + 2 * MaxPasses> timestamps;
                    std::array<Debug::Profiler::GPU, MaxPasses> passes;
                    int passCount = 0;
                    bool overflow = false;
                };

                /// <summary>
                /// GPU計測用のリソースと現在の記録先をまとめた構造体
                /// </summary>
                struct GPUProfilerResources
                {
                    std::array<FrameQueries, FrameCount> slots;
                    FrameQueries* pRecording = nullptr;
                    bool available           = false;
                } g;

                /// <summary>
                /// 指定した種類のクエリを作成する内部関数
                /// </summary>
                /// <param name="query">作成したクエリの格納先</param>
                /// <param name="type">作成するクエリの種類</param>
                /// <returns>クエリの作成に成功した場合はtrue</returns>
                bool CreateQuery(Query& query, D3D11_QUERY type)
                {
                    const D3D11_QUERY_DESC desc {type, 0};
                    return SUCCEEDED(GetDevice()->CreateQuery(&desc, query.ReleaseAndGetAddressOf()));
                }

                /// <summary>
                /// GPUの処理完了を待たずにクエリの結果を取得する内部関数
                /// </summary>
                /// <typeparam name="T">クエリの種類に対応する結果の型</typeparam>
                /// <param name="query">結果を取得するクエリ</param>
                /// <param name="value">計測結果の格納先</param>
                /// <returns>取得済みの場合はS_OK、未完了の場合はS_FALSE、失敗した場合はエラーコード</returns>
                template<class T>
                HRESULT ReadQuery(const Query& query, T& value)
                {
                    return GetDeviceContext()->GetData(query.Get(), &value, sizeof(T), D3D11_ASYNC_GETDATA_DONOTFLUSH);
                }

                /// <summary>
                /// 1フレーム分のタイムスタンプをミリ秒に変換し、描画処理ごとに集計する内部関数
                /// </summary>
                /// <param name="slot">集計するフレームのクエリ</param>
                /// <param name="result">集計した計測結果の格納先</param>
                /// <returns>集計できた場合はS_OK、取得待ちの場合はS_FALSE、無効な場合はエラーコード</returns>
                HRESULT ResolveQueries(const FrameQueries& slot, Debug::Profiler::GPUResult& result)
                {
                    D3D11_QUERY_DATA_TIMESTAMP_DISJOINT timing {};
                    HRESULT hr = ReadQuery(slot.disjoint, timing);
                    if (hr != S_OK)
                    {
                        return hr;
                    }

                    // 時刻の連続性が保証されない場合や計測区間が上限を超えた場合は、フレーム全体を無効にする。
                    if (slot.overflow || timing.Disjoint || timing.Frequency == 0)
                    {
                        return E_FAIL;
                    }

                    const double millisecondsPerTick = 1000.0 / static_cast<double>(timing.Frequency);

                    // 最初の1組はシーン全体、2組目以降は描画処理ごとに経過時間を合算する。
                    for (int i = 0; i <= slot.passCount; ++i)
                    {
                        UINT64 startTime = 0;
                        UINT64 endTime   = 0;

                        hr = ReadQuery(slot.timestamps[2 * i], startTime);
                        if (hr != S_OK)
                        {
                            return hr;
                        }

                        hr = ReadQuery(slot.timestamps[2 * i + 1], endTime);
                        if (hr != S_OK)
                        {
                            return hr;
                        }
                        if (endTime < startTime)
                        {
                            return E_FAIL;
                        }

                        const double ms = (endTime - startTime) * millisecondsPerTick;
                        if (i == 0)
                        {
                            result.totalMs = ms;
                        }
                        else
                        {
                            result.ms[static_cast<std::size_t>(slot.passes[i - 1])] += ms;
                        }
                    }

                    if (slot.pipeline)
                    {
                        D3D11_QUERY_DATA_PIPELINE_STATISTICS data {};
                        hr = ReadQuery(slot.pipeline, data);
                        if (hr == S_FALSE)
                        {
                            return hr;
                        }
                        if (hr == S_OK)
                        {
                            result.hasStats   = true;
                            result.vertices   = data.IAVertices;
                            result.primitives = data.IAPrimitives;
                        }
                    }
                    return S_OK;
                }
            }  // namespace

            /// <summary>
            /// シーン全体と各描画区間の計測に使用するクエリを作成する
            /// </summary>
            void Initialize()
            {
                for (auto& slot : g.slots)
                {
                    if (!CreateQuery(slot.disjoint, D3D11_QUERY_TIMESTAMP_DISJOINT))
                    {
                        Shutdown();
                        return;
                    }

                    for (auto& query : slot.timestamps)
                    {
                        if (!CreateQuery(query, D3D11_QUERY_TIMESTAMP))
                        {
                            Shutdown();
                            return;
                        }
                    }

                    // パイプライン統計に対応しない場合も時間計測は継続する。
                    CreateQuery(slot.pipeline, D3D11_QUERY_PIPELINE_STATISTICS);
                }
                g.available = true;
            }

            /// <summary>
            /// GPU計測用のクエリをすべて解放する
            /// </summary>
            void Shutdown()
            {
                g.available  = false;
                g.pRecording = nullptr;
                for (auto& slot : g.slots)
                {
                    slot = {};
                }
            }

            /// <summary>
            /// 取得可能なフレームの計測結果を履歴に反映し、使用したクエリを再利用できる状態に戻す
            /// </summary>
            void Collect()
            {
                for (auto& slot : g.slots)
                {
                    if (slot.frameID == 0)
                    {
                        continue;
                    }

                    // S_FALSEの場合は使用中のまま残し、次のフレームで再度確認する。
                    Debug::Profiler::GPUResult result;
                    const HRESULT hr = ResolveQueries(slot, result);
                    if (hr != S_FALSE)
                    {
                        result.state = hr == S_OK ? Debug::Profiler::GPUState::Ready : Debug::Profiler::GPUState::Invalid;
                        Debug::Profiler::AcceptGPU(slot.frameID, result);
                        slot.frameID = 0;
                    }
                }
            }

            /// <summary>
            /// 空いているクエリを使用してシーン全体のGPU計測を開始する
            /// </summary>
            /// <param name="frame">計測対象のフレーム</param>
            void BeginScene(Debug::Profiler::Frame& frame)
            {
                if (!g.available)
                {
                    return;
                }

                // 未回収のクエリは上書きしない。全枠が使用中ならこのフレームだけ計測を省く。
                for (auto& slot : g.slots)
                {
                    if (slot.frameID != 0)
                    {
                        continue;
                    }

                    g.pRecording    = &slot;
                    slot.frameID    = frame.id;
                    slot.passCount  = 0;
                    slot.overflow   = false;
                    frame.gpu.state = Debug::Profiler::GPUState::Pending;

                    const auto context = GetDeviceContext();
                    context->Begin(slot.disjoint.Get());
                    if (slot.pipeline)
                    {
                        context->Begin(slot.pipeline.Get());
                    }
                    context->End(slot.timestamps[0].Get());
                    return;
                }

                frame.gpu.state = Debug::Profiler::GPUState::Skipped;
            }

            /// <summary>
            /// シーン全体の終了時刻を記録し、パイプライン統計と時刻の計測を終了する
            /// </summary>
            void EndScene()
            {
                if (g.pRecording == nullptr)
                {
                    return;
                }

                const auto context = GetDeviceContext();
                context->End(g.pRecording->timestamps[1].Get());
                if (g.pRecording->pipeline)
                {
                    context->End(g.pRecording->pipeline.Get());
                }
                context->End(g.pRecording->disjoint.Get());
                g.pRecording = nullptr;
            }

            /// <summary>
            /// 計測する描画処理と開始時刻を記録する
            /// </summary>
            /// <param name="pass">描画処理の種類</param>
            /// <param name="enabled">この描画処理を計測する場合はtrue</param>
            Scope::Scope(Debug::Profiler::GPU pass, bool enabled)
            {
                if (!enabled || g.pRecording == nullptr)
                {
                    return;
                }

                if (g.pRecording->passCount == MaxPasses)
                {
                    g.pRecording->overflow = true;
                    return;
                }

                g.pRecording->passes[g.pRecording->passCount++] = pass;
                m_index                                         = 2 * g.pRecording->passCount;
                GetDeviceContext()->End(g.pRecording->timestamps[m_index].Get());
            }

            /// <summary>
            /// 計測を開始した描画区間の終了時刻を記録する
            /// </summary>
            Scope::~Scope()
            {
                if (m_index >= 0)
                {
                    GetDeviceContext()->End(g.pRecording->timestamps[m_index + 1].Get());
                }
            }
        }  // namespace GPUProfiler
    }  // namespace Render
}  // namespace System
#endif  // ENABLE_PROFILER
