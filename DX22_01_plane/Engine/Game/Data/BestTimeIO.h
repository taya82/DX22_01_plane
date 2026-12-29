#pragma once

#include <filesystem>
#include <functional>
#include <map>
#include <string>

namespace Game
{
    namespace Data
    {
        /// <summary>
        /// タイムアタックのステージごとに自己ベストを保存する
        /// </summary>
        class BestTimeIO
        {
        public:
            using Records = std::map<std::string, double, std::less<>>;

            static constexpr const char* DEFAULT_FILE_PATH = "Assets/JSON/BestTime.json";

            BestTimeIO() = delete;

            // 未クリアのステージは記録に含めない。
            static bool Load(Records& records, const std::filesystem::path& path = DEFAULT_FILE_PATH);
            static bool Update(const std::string& sceneName, double seconds, const std::filesystem::path& path = DEFAULT_FILE_PATH);
        };
    }  // namespace Data
}  // namespace Game
