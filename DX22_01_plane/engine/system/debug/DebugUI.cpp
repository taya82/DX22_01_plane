#include "DebugUI.h"

#include <utility>

#include "engine/system/ui/ImGuiLayer.h"

namespace System
{
    namespace Debug
    {
        /// <summary>
        /// Debugビルドの場合だけ、開発用UIを共通ImGuiLayerへ登録する
        /// </summary>
        void DebugUI::RegisterDebugFunction(DebugFunctionName name,
                                            DebugFunction function)
        {
#ifdef _DEBUG
            UI::ImGuiLayer::RegisterPanel(std::move(name), std::move(function));
#else
            (void)name;
            (void)function;
#endif
        }

        /// <summary>
        /// Debugビルドの場合だけ、開発用UIを共通ImGuiLayerから登録解除する
        /// </summary>
        void DebugUI::UnregisterDebugFunction(const DebugFunctionName& name)
        {
#ifdef _DEBUG
            UI::ImGuiLayer::UnregisterPanel(name);
#else
            (void)name;
#endif
        }
    }  // namespace Debug
}  // namespace System
