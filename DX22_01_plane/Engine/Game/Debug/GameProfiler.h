#pragma once

#include "Engine/System/Debug/Profiler.h"

#ifdef ENABLE_PROFILER
namespace Game
{
    namespace Debug
    {
        namespace GameProfiler
        {
            namespace Profiler = System::Debug::Profiler;

            /// <summary>
            /// 起動時に登録したゲーム固有の計測項目のIDを保持する構造体
            /// </summary>
            struct Items
            {
                Profiler::CPU trackUpload = Profiler::CPU::Invalid;

                Profiler::GPU desert   = Profiler::GPU::Invalid;
                Profiler::GPU car      = Profiler::GPU::Invalid;
                Profiler::GPU sandDust = Profiler::GPU::Invalid;

                Profiler::CounterID grounded      = Profiler::CounterID::Invalid;
                Profiler::CounterID dust          = Profiler::CounterID::Invalid;
                Profiler::CounterID tiles         = Profiler::CounterID::Invalid;
                Profiler::CounterID capacity      = Profiler::CounterID::Invalid;
                Profiler::CounterID textureBytes  = Profiler::CounterID::Invalid;
                Profiler::CounterID uploadBytes   = Profiler::CounterID::Invalid;
                Profiler::CounterID reallocations = Profiler::CounterID::Invalid;
            };

            void Register();
            [[nodiscard]] const Items& GetItems();
        }  // namespace GameProfiler
    }  // namespace Debug
}  // namespace Game

    #define GAME_PROFILE_CPU(id) ::System::Debug::Profiler::CPUScope PROFILE_JOIN(cpuScope, __LINE__)(::Game::Debug::GameProfiler::GetItems().id)
    #define GAME_PROFILE_COUNT(id, value) \
        (::System::Debug::Profiler::Counter(::Game::Debug::GameProfiler::GetItems().id) += static_cast<std::int64_t>(value))
    #define GAME_PROFILE_SET(id, value) \
        (::System::Debug::Profiler::Counter(::Game::Debug::GameProfiler::GetItems().id) = static_cast<std::int64_t>(value))
#else
    #define GAME_PROFILE_CPU(id)          ((void)0)
    #define GAME_PROFILE_COUNT(id, value) ((void)0)
    #define GAME_PROFILE_SET(id, value)   ((void)0)
#endif  // ENABLE_PROFILER
