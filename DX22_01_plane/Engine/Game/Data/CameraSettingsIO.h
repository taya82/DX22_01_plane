#pragma once

#include <filesystem>
#include <string>

#include "CameraSettings.h"

namespace Game
{
    namespace Data
    {
        class CameraSettingsIO
        {
        public:
            static constexpr const char* DEFAULT_FILE_PATH = "assets/json/MainCameraSettings.json";

            // 失敗時には呼び出し元の設定を変更しない。
            static bool Load(CameraSettings& settings,
                             std::string& message,
                             const std::filesystem::path& path = DEFAULT_FILE_PATH);
            static bool Save(const CameraSettings& settings,
                             std::string& message,
                             const std::filesystem::path& path = DEFAULT_FILE_PATH);

            static CameraSettings Sanitize(CameraSettings settings);
        };
    }  // namespace Data
}  // namespace Game
