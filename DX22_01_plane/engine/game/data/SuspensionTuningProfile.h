#pragma once

namespace Game
{
    namespace Data
    {
        /// <summary>
        /// 1アクスル（前輪または後輪）分のプレイヤー調整項目
        /// </summary>
        struct SuspensionAxleTuning
        {
            float springStiffness    = 1200.0f;
            float compressionDamping = 140.0f;
            float reboundDamping     = 220.0f;
            float bumpStopStartRatio = 0.75f;
            float bumpStopMaxForce   = 3000.0f;
            float maxForce           = 5000.0f;
        };

        /// <summary>
        /// アンチロールバーのプレイヤー調整項目
        /// </summary>
        struct SuspensionAntiRollTuning
        {
            float frontStiffness = 500.0f;
            float rearStiffness  = 400.0f;
            float maxForce       = 1000.0f;
        };

        /// <summary>
        /// フリー走行で編集し、タイムアタックへ引き継ぐサスペンション設定
        /// </summary>
        struct SuspensionTuningProfile
        {
            static constexpr int CURRENT_VERSION = 1;

            int version = CURRENT_VERSION;
            SuspensionAxleTuning front;
            SuspensionAxleTuning rear;
            SuspensionAntiRollTuning antiRoll;
        };
    }  // namespace Data
}  // namespace Game
