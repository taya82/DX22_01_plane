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
            // 最大圧縮量を0.1～0.55 mの範囲で調整できる
            static constexpr float MIN_STROKE_LENGTH = 0.1f;
            static constexpr float MAX_STROKE_LENGTH = 0.55f;

            // フロントのデフォルト値で初期化
            float springStiffness    = 3200.0f;
            float strokeLength       = 0.55f;
            float compressionDamping = 400.0f;
            float reboundDamping     = 700.0f;
            float bumpStopStartRatio = 0.75f;
            float bumpStopMaxForce   = 1000.0f;
            float maxForce           = 4000.0f;
        };

        /// <summary>
        /// アンチロールバーのプレイヤー調整項目
        /// </summary>
        struct SuspensionAntiRollTuning
        {
            float frontStiffness = 600.0f;
            float rearStiffness  = 1000.0f;
            float maxForce       = 500.0f;
        };

        /// <summary>
        /// フリー走行で編集し、タイムアタックへ引き継ぐサスペンション設定
        /// </summary>
        struct SuspensionTuningProfile
        {
            static constexpr int CURRENT_VERSION = 4;

            int version = CURRENT_VERSION;
            SuspensionAxleTuning front {
                3200.0f,
                0.55f,
                400.0f,
                700.0f,
                0.75f,
                1000.0f,
                4000.0f,
            };
            SuspensionAxleTuning rear {
                3000.0f,
                0.55f,
                400.0f,
                750.0f,
                0.75f,
                1200.0f,
                4500.0f,
            };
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
            static constexpr int CURRENT_VERSION      = 4;
            static constexpr std::size_t PRESET_COUNT = 3;

            int version                   = CURRENT_VERSION;
            std::size_t activePresetIndex = 0;
            std::array<SuspensionPresetSlot, PRESET_COUNT> presets;
        };
    }  // namespace Data
}  // namespace Game
