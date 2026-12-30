#pragma once

#ifdef ENABLE_PROFILER
namespace System
{
    namespace Debug
    {
        namespace ProfilerPanel
        {
            // プロファイラーの表示切り替えとパネルの描画を行う
            void Draw();
        }  // namespace ProfilerPanel
    }  // namespace Debug
}  // namespace System
#endif  // ENABLE_PROFILER
