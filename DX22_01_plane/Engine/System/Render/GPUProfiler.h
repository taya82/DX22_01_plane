#pragma once

#include "Engine/System/Debug/Profiler.h"

#ifdef ENABLE_PROFILER
namespace System
{
    namespace Render
    {
        namespace GPUProfiler
        {
            void Initialize();
            void Shutdown();

            // 前フレームまでの計測結果を回収する
            void Collect();

            // シーン全体の計測を開始・終了する
            void BeginScene(Debug::Profiler::Frame& frame);
            void EndScene();

            /// <summary>
            /// スコープ内の描画処理の開始時刻と終了時刻をGPUに記録するクラス
            /// </summary>
            class Scope
            {
            public:
                explicit Scope(Debug::Profiler::GPU pass, bool enabled = true);
                ~Scope();
                Scope(const Scope&)            = delete;
                Scope& operator=(const Scope&) = delete;

            private:
                int m_index = -1;  // 開始時刻を記録するクエリの添字。計測しない場合は-1
            };
        }  // namespace GPUProfiler
    }  // namespace Render
}  // namespace System

    #define PROFILE_GPU(id) ::System::Render::GPUProfiler::Scope PROFILE_JOIN(gpuScope, __LINE__)(::System::Debug::Profiler::GPU::id)
#else
    #define PROFILE_GPU(...) ((void)0)
#endif  // ENABLE_PROFILER
