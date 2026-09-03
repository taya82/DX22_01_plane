#pragma once

#include <algorithm>
#include <string>
#include <string_view>

namespace Game
{
    namespace Data
    {
        /// <summary>
        /// <para>2Dのアニメーションクリップを表現する構造体</para>
        /// <para>クリップの情報を取得出来る</para>
        /// </summary>
        struct AnimationClip2D
        {
            std::string clipName;  // アニメーションクリップの名前
            int startFrame;        // 開始フレーム番号
            int endFrame;          // 終了フレーム番号
            float frameRate;       // 一秒あたりのフレーム再生速度
            bool isLoop;           // ループさせるかどうか

            AnimationClip2D();
            AnimationClip2D(std::string_view name, int start, int end, float rate, bool isLoop);

            [[nodiscard]] bool IsFinishedClip(float time) const;  // 最後まで再生し終えたを返す

            // --- ゲッター ---

            [[nodiscard]] int GetFrameCount() const
            {
                return (endFrame) - (startFrame) + 1;
            }

            [[nodiscard]] int GetFrameIndex(float time) const
            {
                const int frameCount = GetFrameCount();
                const int index      = static_cast<int>(time * frameRate);

                return startFrame + (isLoop ? index % frameCount : std::min(index, frameCount - 1));
            }
        };
    }  // namespace Data
}  // namespace Game
