#pragma once

#include <array>
#include <cstddef>
#include <string>

namespace Game
{
    namespace Data
    {
        /// <summary>
        /// 1アクスル（前輪または後輪）分のプレイヤー調整項目
        /// </summary>
        struct SuspensionAxleTuning
        {
            static constexpr float MIN_STROKE_LENGTH = 0.1f;
            static constexpr float MAX_STROKE_LENGTH = 0.9f;
            static constexpr float DEFAULT_FRONT_STROKE_LENGTH = 0.6f;
            static constexpr float DEFAULT_REAR_STROKE_LENGTH  = 0.75f;

            float springStiffness    = 1200.0f;
            float strokeLength       = DEFAULT_FRONT_STROKE_LENGTH;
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
            static constexpr int CURRENT_VERSION = 2;

            int version = CURRENT_VERSION;
            SuspensionAxleTuning front;
            SuspensionAxleTuning rear;
            SuspensionAntiRollTuning antiRoll;
        };

        /// <summary>
        /// 1つの保存スロットに格納するサスペンション設定
        /// </summary>
        struct SuspensionPresetSlot
        {
            bool used = false;
            std::string name;
            SuspensionTuningProfile profile;
        };

        /// <summary>
        /// 3つのプリセットと、タイムアタックで使用するプリセット番号を管理する
        /// </summary>
        struct SuspensionPresetCollection
        {
            static constexpr int CURRENT_VERSION      = 2;
            static constexpr std::size_t PRESET_COUNT = 3;

            int version = CURRENT_VERSION;
            std::size_t activePresetIndex = 0;
            std::array<SuspensionPresetSlot, PRESET_COUNT> presets;
        };
    }  // namespace Data
}  // namespace Game
