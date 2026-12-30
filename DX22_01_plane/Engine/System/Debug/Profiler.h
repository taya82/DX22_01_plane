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
            /// <summary>
            /// CPUの計測区間を表す列挙型
            /// </summary>
            enum class CPU
            {
                Update,
                FixedUpdate,
                Physics,
                Render,
                TrackUpload,
                UI,
                Present,
                Wait,
                Count
            };

            /// <summary>
            /// GPUで計測する描画処理を表す列挙型
            /// </summary>
            enum class GPU
            {
                Desert,
                Car,
                Shadow,
                SandDust,
                PostProcess,
                Count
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

            // 列挙型の順に、パネル表示とCSV出力に使用する項目名を定義する。
            inline constexpr std::array CPUName {"Update", "FixedUpdate", "Physics", "Render", "TrackUpload", "UI", "Present", "Wait"};
            inline constexpr std::array GPUName {"Desert", "Car", "Shadow", "SandDust", "PostProcess"};
            inline constexpr std::array StateName {"unavailable", "pending", "ready", "invalid", "skipped"};
            static_assert(CPUName.size() == static_cast<std::size_t>(CPU::Count));
            static_assert(GPUName.size() == static_cast<std::size_t>(GPU::Count));

            /// <summary>
            /// シーン全体と描画処理ごとのGPUの処理時間、入力アセンブラーの統計を保持する構造体
            /// </summary>
            struct GPUResult
            {
                GPUState state = GPUState::Unavailable;
                double totalMs = 0.0;
                std::array<double, GPUName.size()> ms {};
                std::uint64_t vertices   = 0;
                std::uint64_t primitives = 0;
                bool hasStats            = false;
            };

            /// <summary>
            /// 1フレームの描画回数、物理演算の実行回数、走行中のエフェクトの状態を保持する構造体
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
                int grounded               = -1;     // 接地輪数。車両を更新していない場合は-1

                // 砂埃とタイヤ跡
                std::uint32_t dust          = 0;
                std::uint32_t tiles         = 0;
                std::uint32_t capacity      = 0;  // 確保済みの区画数
                std::uint32_t textureBytes  = 0;
                std::uint32_t uploadBytes   = 0;
                std::uint32_t reallocations = 0;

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
                std::array<double, CPUName.size()> cpu {};
                GPUResult gpu;
                Counters counters;

                [[nodiscard]] double WorkMs() const;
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
                CPU m_id;
                CPUScope* m_pParent;
                Clock::time_point m_startTime;
                Clock::duration m_childTime {};
            };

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
            [[nodiscard]] Counters& Counts();
            [[nodiscard]] std::size_t Size();
            [[nodiscard]] const Frame& At(std::size_t index);

            // --- 集計・保存 ---
            [[nodiscard]] Statistics Summarize(double spikeMs);
            [[nodiscard]] std::vector<Frame> Snapshot();
            [[nodiscard]] std::string ExportCSV(std::vector<Frame> frames);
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
