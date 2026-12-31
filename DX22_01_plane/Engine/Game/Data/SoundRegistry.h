#pragma once

namespace Game
{
    namespace Data
    {
        /// <summary>
        /// 各シーンで使用するBGMとSEを事前に読み込む
        /// </summary>
        namespace SoundRegistry
        {
            void PreloadTitle();
            void PreloadTimeAttack();
            void PreloadFreeRun();
            void PreloadPause();
        }  // namespace SoundRegistry
    }  // namespace Data
}  // namespace Game
