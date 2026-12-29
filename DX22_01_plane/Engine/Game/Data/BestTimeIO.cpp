//インクルード=================================================
#include "BestTimeIO.h"
#include <Windows.h>

#include <cmath>
#include <external/nlohmann/json.h>
#include <fstream>
#include <system_error>

#include "Engine/System/Debug/Logger.h"

namespace Game
{
    namespace Data
    {
        namespace
        {
            using Json = nlohmann::json;

            /// <summary>
            /// 一時ファイルへの書き込みが完了してから、既存の自己ベストを置き換える
            /// </summary>
            bool Save(const BestTimeIO::Records& records, const std::filesystem::path& path)
            {
                std::error_code error;
                if (const auto parent = path.parent_path(); !parent.empty())
                {
                    std::filesystem::create_directories(parent, error);
                    if (error)
                    {
                        return false;
                    }
                }

                auto temporary = path;
                temporary += ".tmp";

                std::ofstream file(temporary, std::ios::trunc);
                if (!file)
                {
                    return false;
                }

                file << Json(records).dump(4) << '\n';
                file.close();
                return file && MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
            }
        }  // namespace

        /// <summary>
        /// シーン名をキーに自己ベストを読み込む。初回は記録のない状態で開始する
        /// </summary>
        /// <param name="records">ステージごとの自己ベスト [s]</param>
        /// <param name="path">読み込み元のJSONファイルのパス</param>
        /// <returns>読み込みに成功した場合、またはファイルがまだない場合はtrue</returns>
        bool BestTimeIO::Load(Records& records, const std::filesystem::path& path)
        {
            records.clear();
            std::ifstream file(path);
            if (!file)
            {
                std::error_code error;
                if (!std::filesystem::exists(path, error) && !error)
                {
                    return true;
                }
                System::Debug::Logger::Warn("Failed to open best times: ", path);
                return false;
            }

            const auto root = Json::parse(file, nullptr, false);
            if (!root.is_object() || file.bad())
            {
                System::Debug::Logger::Warn("Failed to read best times: ", path);
                return false;
            }

            for (const auto& [name, value] : root.items())
            {
                if (value.is_number())
                {
                    const double seconds = value.get<double>();
                    if (std::isfinite(seconds) && seconds > 0.0)
                    {
                        records.emplace(name, seconds);
                    }
                }
            }
            return true;
        }

        /// <summary>
        /// 初クリアまたは前回の自己ベストより速い場合だけ、確定タイムを保存する
        /// </summary>
        /// <param name="sceneName">クリアしたステージのシーン名</param>
        /// <param name="seconds">ゴール通過時に確定したタイム [s]</param>
        /// <param name="path">保存先のJSONファイルのパス</param>
        /// <returns>自己ベストを更新して保存した場合はtrue</returns>
        bool BestTimeIO::Update(const std::string& sceneName, double seconds, const std::filesystem::path& path)
        {
            Records records;
            if (sceneName.empty() || !std::isfinite(seconds) || seconds <= 0.0 || !Load(records, path))
            {
                return false;
            }

            if (const auto it = records.find(sceneName); it != records.end() && seconds >= it->second)
            {
                return false;
            }

            records[sceneName] = seconds;
            if (!Save(records, path))
            {
                System::Debug::Logger::Warn("Failed to save best times: ", path);
                return false;
            }
            return true;
        }
    }  // namespace Data
}  // namespace Game
