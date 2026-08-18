#pragma once

#include <functional>
#include <string>

namespace System
{
    namespace Debug
    {
        /// <summary>
        /// Debugビルド限定のImGuiパネルをImGuiLayerへ登録する窓口
        /// </summary>
        class DebugUI
        {
        public:
            using DebugFunctionName = std::string;
            using DebugFunction     = std::function<void(void)>;

            DebugUI() = delete;

            static void RegisterDebugFunction(DebugFunctionName name,
                                              DebugFunction function);
            static void UnregisterDebugFunction(const DebugFunctionName& name);
        };
    }  // namespace Debug
}  // namespace System
