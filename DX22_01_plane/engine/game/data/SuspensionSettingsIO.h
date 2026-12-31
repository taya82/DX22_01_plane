#pragma once

#include <filesystem>
#include <string>
#include <string_view>

#include "SuspensionTuningProfile.h"

namespace Game
{
    namespace Data
    {
        /// <summary>
        /// サスペンション設定の読み込み結果
        /// </summary>
        struct SuspensionSettingsLoadResult
        {
            SuspensionPresetCollection collection;
            bool succeeded            = false;
            bool fileMissing          = false;
            bool migratedLegacyFormat = false;
            std::string message;
        };

        /// <summary>
        /// サスペンション調整値のJSON入出力を担当する
        /// </summary>
        class SuspensionSettingsIO
        {
        public:
            static constexpr std::string_view DEFAULT_FILE_PATH = "Assets/JSON/SuspensionSettings.json";

            SuspensionSettingsIO() = delete;

            // JSONファイルから3つのプリセットを読み込む
            [[nodiscard]] static SuspensionSettingsLoadResult Load(const std::filesystem::path& filePath = DEFAULT_FILE_PATH);
            // 3つのプリセットとアクティブ番号を、1つのJSONファイルへ保存する
            static bool Save(const SuspensionPresetCollection& collection,
                             const std::filesystem::path& filePath = DEFAULT_FILE_PATH,
                             std::string* errorMessage             = nullptr);

            // 読み込み値やUI入力値を、ゲームで許可している調整範囲内へ補正する
            [[nodiscard]] static SuspensionTuningProfile Sanitize(const SuspensionTuningProfile& profile);
            // プリセット番号、名前、各調整値を安全な状態へ補正する
            [[nodiscard]] static SuspensionPresetCollection Sanitize(const SuspensionPresetCollection& collection);

            // --- ゲッター ---

            [[nodiscard]] static SuspensionTuningProfile GetDefaultProfile();

            [[nodiscard]] static SuspensionPresetCollection GetDefaultPresets();
        };
    }  // namespace Data
}  // namespace Game
