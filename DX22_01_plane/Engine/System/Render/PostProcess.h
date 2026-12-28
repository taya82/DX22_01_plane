#pragma once

namespace System
{
    namespace Render
    {
        // ポストプロセスを適用する
        void ApplyPostProcess(float blurWidth, bool bloomEnabled);
        void FinalizePostProcess();
    }  // namespace Render
}  // namespace System
