#pragma once

#ifdef ENABLE_PROFILER
    #include <array>
    #include <chrono>
    #include <cstddef>
    #include <cstdint>
    #include <string>
    #include <vector>

namespace System
{
    namespace Debug
    {
        namespace Profiler
        {
            inline constexpr std::size_t MaxCPUItems = 16;
            inline constexpr std::size_t MaxGPUItems = 16;
            inline constexpr std::size_t MaxCounters = 16;

            /// <summary>
            /// CPUの計測区間のID。追加項目には組み込み項目に続くIDを割り当てる
            /// </summary>
            enum class CPU : std::size_t
            {
                Update,
                FixedUpdate,
                Physics,
                Render,
                UI,
                Present,
                Wait,
                BuiltInCount,
                Invalid = MaxCPUItems
            };

            /// <summary>
            /// GPUの描画処理のID。追加項目には組み込み項目に続くIDを割り当てる
            /// </summary>
            enum class GPU : std::size_t
            {
                Shadow,
                PostProcess,
                BuiltInCount,
                Invalid = MaxGPUItems
            };

            /// <summary>
            /// 起動時に登録するカウンターのID
            /// </summary>
            enum class CounterID : std::size_t
            {
                Invalid = MaxCounters
            };

            /// <summary>
            /// パネルでのカウンターの表示形式
            /// </summary>
            enum class CounterFormat
            {
                Integer,
                KiB,
                MiB
            };

            /// <summary>
            /// カウンターの表示名、CSVの列名とフレーム開始時の初期値
            /// </summary>
            struct CounterInfo
            {
                std::string name;
                std::string csvName;
                CounterFormat format      = CounterFormat::Integer;
                std::int64_t initialValue = 0;  // 負の初期値はパネルで未計測として表示する
                bool highlightPositive    = false;
            };

            /// <summary>
            /// 起動時に登録した計測項目をID順に保持する構造体
            /// </summary>
            struct Registry
            {
                Registry();

                std::vector<std::string> cpuNames;
                std::vector<std::string> gpuNames;
                std::vector<CounterInfo> counters;
            };

            /// <summary>
            /// GPUの計測結果の取得状態を表す列挙型
            /// </summary>
            enum class GPUState
            {
                Unavailable,  // GPU計測が利用できない
                Pending,      // 計測結果の取得待ち
                Ready,        // 計測結果を取得済み
                Invalid,      // 計測結果が無効
                Skipped,      // 空きクエリがなく計測を省略
            };

            inline constexpr std::size_t Capacity = 3600;  // 保持するフレーム数（120 FPSで約30秒）

            inline constexpr std::array StateName {"unavailable", "pending", "ready", "invalid", "skipped"};

            /// <summary>
            /// シーン全体と描画処理ごとのGPUの処理時間、入力アセンブラーの統計を保持する構造体
            /// </summary>
            struct GPUResult
            {
                GPUState state = GPUState::Unavailable;
                double totalMs = 0.0;
                std::array<double, MaxGPUItems> ms {};
                std::uint64_t vertices   = 0;
                std::uint64_t primitives = 0;
                bool hasStats            = false;
            };

            /// <summary>
            /// 1フレームの描画や物理演算の回数と設定を保持する構造体
            /// </summary>
            struct Counters
            {
                // 描画と物理演算
                std::uint32_t draws        = 0;
                std::uint32_t fixedSteps   = 0;
                std::uint32_t physicsSteps = 0;
                std::uint32_t sweeps       = 0;
                double fetchMs             = 0.0;  // Physicsのうち、結果の取得に要した時間（ミリ秒）
                bool gpuDynamics           = false;
                bool vSync                 = false;  // Presentで指定した垂直同期の有無
                bool frameLimitEnabled     = true;   // EndFrameでのFPS制限の有無

                // ポストプロセス
                bool bloom = false;
                bool blur  = false;
            };

            /// <summary>
            /// 1フレームの計測結果を保持する構造体
            /// </summary>
            struct Frame
            {
                std::uint64_t id = 0;
                double elapsedMs = 0.0;
                float targetFPS  = 0.0f;
                std::array<double, MaxCPUItems> cpu {};
                GPUResult gpu;
                Counters counters;
                std::array<std::int64_t, MaxCounters> counterValues {};

                [[nodiscard]] double WorkMs() const;
            };

            /// <summary>
            /// 非同期保存用に計測項目と履歴をまとめて保持する構造体
            /// </summary>
            struct Recording
            {
                Registry registry;
                std::vector<Frame> frames;
            };

            /// <summary>
            /// 記録したフレームから求めたFPSとフレーム時間の統計を保持する構造体
            /// </summary>
            struct Statistics
            {
                double averageFPS    = 0.0;
                double low1          = 0.0;  // 遅い方から1%のフレームの平均時間をFPSに換算した値
                double low01         = 0.0;  // 遅い方から0.1%のフレームの平均時間をFPSに換算した値
                double p99Ms         = 0.0;  // フレーム時間の99パーセンタイル（ミリ秒）
                double worstMs       = 0.0;
                std::uint32_t spikes = 0;
            };

            /// <summary>
            /// スコープ内のCPUの処理時間を計測するクラス
            /// </summary>
            class CPUScope
            {
            public:
                explicit CPUScope(CPU id);
                ~CPUScope();
                CPUScope(const CPUScope&)            = delete;
                CPUScope& operator=(const CPUScope&) = delete;

            private:
                using Clock = std::chrono::steady_clock;

            private:
                double& m_timeMs;
                CPUScope* m_pParent;
                Clock::time_point m_startTime;
                Clock::duration m_childTime {};
            };

            // --- 計測項目の登録（初期化前のみ） ---
            [[nodiscard]] CPU RegisterCPU(std::string name);
            [[nodiscard]] GPU RegisterGPU(std::string name);
            [[nodiscard]] CounterID RegisterCounter(CounterInfo info);

            // --- 初期化・終了処理 ---
            void Initialize();
            void Shutdown();

            // --- フレーム計測（メインスレッド専用） ---
            void BeginFrame(double elapsedMs, float targetFPS);
            void BeginScene();
            void EndScene();
            void AcceptGPU(std::uint64_t id, const GPUResult& result);

            // --- 記録の制御 ---
            void Reset();
            void SetPaused(bool paused);

            // --- ゲッター ---
            [[nodiscard]] bool IsPaused();
            [[nodiscard]] const Registry& GetRegistry();
            [[nodiscard]] Counters& Counts();
            [[nodiscard]] std::int64_t& Counter(CounterID id);
            [[nodiscard]] std::size_t Size();
            [[nodiscard]] const Frame& At(std::size_t index);

            // --- 集計・保存 ---
            [[nodiscard]] Statistics Summarize(double spikeMs);
            [[nodiscard]] Recording Snapshot();
            [[nodiscard]] std::string ExportCSV(Recording recording);
        }  // namespace Profiler
    }  // namespace Debug
}  // namespace System

// 同じ関数で複数の区間を計測できるよう、行番号を変数名に付ける。
    #define PROFILE_JOIN_IMPL(a, b) a##b
    #define PROFILE_JOIN(a, b)      PROFILE_JOIN_IMPL(a, b)
    #define PROFILE_CPU(id)         ::System::Debug::Profiler::CPUScope PROFILE_JOIN(cpuScope, __LINE__)(::System::Debug::Profiler::CPU::id)
    #define PROFILE_COUNT(expr)     (::System::Debug::Profiler::Counts().expr)
#else
    #define PROFILE_CPU(id)     ((void)0)
    #define PROFILE_COUNT(expr) ((void)0)
#endif  // ENABLE_PROFILER
