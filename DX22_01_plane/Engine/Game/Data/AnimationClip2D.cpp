//インクルード=================================================
#include "AnimationClip2D.h"

namespace Game
{
    namespace Data
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        AnimationClip2D::AnimationClip2D() :
            clipName(),
            startFrame(0),
            endFrame(0),
            frameRate(1.0f),
            isLoop(true)
        {}

        /// <summary>
        /// 値を指定するコンストラクタ
        /// </summary>
        /// <param name="name">クリップの名前</param>
        /// <param name="start">開始するフレーム番号</param>
        /// <param name="end">終了するフレーム番号</param>
        /// <param name="rate">一秒あたりのフレーム再生速度</param>
        /// <param name="isloop">ループさせるかどうか</param>
        AnimationClip2D::AnimationClip2D(std::string_view name, int start, int end, float rate, bool isloop) :
            clipName(name),
            startFrame(start),
            endFrame(end),
            frameRate(rate),
            isLoop(isloop)
        {
            if (frameRate <= 0.0f)
            {
                frameRate = 1.0f;
            }
        }

        /// <summary>
        /// 最後まで再生し終えたかどうか返す
        /// </summary>
        /// <param name="time">現在のアニメーション再生時間</param>
        /// <returns>最後まで再生し終えたかどうか</returns>
        bool AnimationClip2D::IsFinishedClip(float time) const
        {
            if (isLoop)
            {
                return false;
            }

            // 現在のフレーム数 >= 総フレーム数 で終了とみなす
            return (time * frameRate) >= GetFrameCount();
        }

        /// <summary>
        /// 何枚のフレームで構成されているかを返す
        /// </summary>
        /// <returns>フレーム数</returns>
        int AnimationClip2D::GetFrameCount() const
        {
            return (endFrame) - (startFrame) + 1;
        }

        /// <summary>
        /// 現在表示すべきフレーム番号を返す
        /// </summary>
        /// <param name="time">現在のアニメーション再生時間</param>
        /// <returns>現在表示すべきフレーム番号</returns>
        int AnimationClip2D::GetFrameIndex(float time) const
        {
            int total = GetFrameCount();
            // 時間 × レート で現在のインデックスを算出
            int index = static_cast<int>(time * frameRate);

            if (isLoop)
            {
                index %= total;
            }
            else
            {
                // ループ再生じゃない場合なら最後のフレームで止まる
                if (index >= total)
                {
                    index = total - 1;
                }
            }

            return startFrame + index;
        }
    }  // namespace Data
}  // namespace Game