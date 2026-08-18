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
            SuspensionTuningProfile profile;
            bool succeeded = false;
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
            [[nodiscard]] static SuspensionSettingsLoadResult Load(
                const std::filesystem::path& filePath = DEFAULT_FILE_PATH);
            static bool Save(const SuspensionTuningProfile& profile,
                             const std::filesystem::path& filePath = DEFAULT_FILE_PATH,
                             std::string* errorMessage             = nullptr);
        };
    }  // namespace Data
}  // namespace Game
