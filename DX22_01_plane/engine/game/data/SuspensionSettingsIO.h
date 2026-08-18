#pragma once

#include <filesystem>
#include <string>
#include <string_view>

#include "SuspensionTuningProfile.h"

namespace Game
{
    namespace Data
    {
        struct SuspensionSettingsLoadResult
        {
            SuspensionPresetCollection collection;
            bool succeeded = false;
            bool migratedLegacyFormat = false;
            std::string message;
        };

        /// <summary>
        /// サスペンション調整値のJSON入出力を担当する
        /// </summary>
        class SuspensionSettingsIO
        {
        public:
            static constexpr std::string_view DEFAULT_FILE_PATH = "assets/json/SuspensionSettings.json";

            SuspensionSettingsIO() = delete;

            [[nodiscard]] static SuspensionTuningProfile DefaultProfile();
            [[nodiscard]] static SuspensionTuningProfile Sanitize(const SuspensionTuningProfile& profile);
            [[nodiscard]] static SuspensionPresetCollection DefaultPresets();
            [[nodiscard]] static SuspensionPresetCollection Sanitize(const SuspensionPresetCollection& collection);
            [[nodiscard]] static SuspensionSettingsLoadResult Load(
                const std::filesystem::path& filePath = DEFAULT_FILE_PATH);
            static bool Save(const SuspensionPresetCollection& collection,
                             const std::filesystem::path& filePath = DEFAULT_FILE_PATH,
                             std::string* errorMessage             = nullptr);
        };
    }  // namespace Data
}  // namespace Game
