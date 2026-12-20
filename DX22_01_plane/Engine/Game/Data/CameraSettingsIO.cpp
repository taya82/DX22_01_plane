//インクルード=================================================
#include "CameraSettingsIO.h"
#include <Windows.h>

#include <algorithm>
#include <cmath>
#include <external/nlohmann/json.h>
#include <fstream>
#include <stdexcept>
#include <system_error>

namespace Game
{
    namespace Data
    {
        namespace
        {
            using Json = nlohmann::json;
        }  // namespace

        /// <summary>
        /// JSONファイルからカメラ設定を読み込み、不足項目を初期値で補い、値を検証・補正して適用する
        /// </summary>
        /// <param name="settings">読込結果の格納先。読込に失敗した場合は現在の設定を保持する</param>
        /// <param name="message">読込結果または失敗理由を示すメッセージの出力先</param>
        /// <param name="path">読み込むJSONファイルのパス</param>
        /// <returns>読込と設定の適用に成功した場合はtrue、失敗した場合はfalseを返す</returns>
        bool CameraSettingsIO::Load(CameraSettings& settings, std::string& message, const std::filesystem::path& path)
        {
            try
            {
                std::ifstream file(path);
                if (!file)
                {
                    message = "設定ファイルを開けませんでした。現在の設定を使用します。";
                    return false;
                }

                Json root;
                file >> root;

                if (!root.is_object() || root.value("version", 1) != 1)
                {
                    throw std::runtime_error("version");
                }

                const auto& values = root.at("settings");
                if (!values.is_object())
                {
                    throw std::runtime_error("settings");
                }

                CameraSettings loaded;
                for (const auto& field : CAMERA_SETTING_FIELDS)
                {
                    if (const auto it = values.find(field.key); it != values.end())
                    {
                        if (!it->is_number())
                        {
                            throw std::runtime_error(field.key);
                        }

                        loaded.*field.member = it->get<float>();
                    }
                }

                // 旧設定には発進待機がないため、初回は停止距離から追従する。
                if (!values.contains("startFollowDistance") && values.contains("tpsDistance"))
                {
                    loaded.startFollowDistance = loaded.tpsDistance;
                }
                settings = Sanitize(loaded);
                message  = "設定を読み込みました。範囲外の値は補正されます。";
                return true;
            }
            catch (const std::exception&)
            {
                message = "設定の形式またはバージョンが不正です。現在の設定を使用します。";
                return false;
            }
        }

        /// <summary>
        /// カメラ設定を検証・補正し、一時ファイルへの書き込み完了後に保存先のJSONファイルを置き換える
        /// </summary>
        /// <param name="settings">保存するカメラ設定。補正はコピーに対して行い、元の設定は変更しない</param>
        /// <param name="message">保存結果または失敗理由を示すメッセージの出力先</param>
        /// <param name="path">保存先のJSONファイルのパス。親フォルダがない場合は作成する</param>
        /// <returns>保存先ファイルの置き換えまで成功した場合はtrue、失敗した場合はfalseを返す</returns>
        bool CameraSettingsIO::Save(const CameraSettings& settings, std::string& message, const std::filesystem::path& path)
        {
            std::error_code directoryError;
            if (const std::filesystem::path parent = path.parent_path(); !parent.empty())
            {
                std::filesystem::create_directories(parent, directoryError);
            }

            if (directoryError)
            {
                message = "設定フォルダを作成できませんでした: " + directoryError.message();
                return false;
            }

            const auto sanitized = Sanitize(settings);
            Json values          = Json::object();
            for (const auto& field : CAMERA_SETTING_FIELDS)
            {
                values[field.key] = sanitized.*field.member;
            }

            const Json root = {{"version", 1}, {"settings", values}};

            // 一時ファイルへの書き込み完了後に置き換え、途中失敗で既存設定を壊さない。
            auto temporary = path;
            temporary += ".tmp";

            std::ofstream file(temporary, std::ios::trunc);
            if (!file)
            {
                message = "設定の一時ファイルを保存用に開けませんでした。";
                return false;
            }

            file << root.dump(4) << '\n';
            file.close();
            if (!file)
            {
                message = "設定の一時ファイルへの書き込み中に失敗しました。";
                return false;
            }

            // Windowsのrenameは既存ファイルを置き換えられないためMoveFileExWを使用する。
            if (!MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            {
                message = "設定ファイルを置き換えられませんでした。保存先と書き込み権限を確認してください。";
                return false;
            }

            message = "設定を保存しました。次回起動時にも反映されます。";
            return true;
        }

        /// <summary>
        /// 非有限値を初期値へ戻し、各項目を許容範囲内に補正して、距離や角速度の項目間の整合性を保つ
        /// </summary>
        /// <param name="settings">検証・補正するカメラ設定のコピー</param>
        /// <returns>各項目の範囲と項目間の制約を満たすように補正したカメラ設定</returns>
        CameraSettings CameraSettingsIO::Sanitize(CameraSettings settings)
        {
            const CameraSettings defaults;
            for (const auto& field : CAMERA_SETTING_FIELDS)
            {
                float& value = settings.*field.member;
                value        = std::isfinite(value) ? std::clamp(value, field.minimum, field.maximum) : defaults.*field.member;
            }

            settings.startFollowDistance = (std::max)(settings.startFollowDistance, settings.tpsDistance);
            settings.maxDistance         = (std::max)(settings.maxDistance, settings.startFollowDistance);
            settings.lowSpeedKmh         = (std::min)(settings.lowSpeedKmh, settings.fullDistanceKmh - 1.0f);
            settings.lookAheadMax        = (std::max)(settings.lookAheadMax, settings.lookAheadBase);
            settings.turnRateDeadZone    = (std::min)(settings.turnRateDeadZone, settings.turnRateLimit);
            settings.blurFullKmh         = (std::max)(settings.blurFullKmh, settings.blurStartKmh + 1.0f);

            return settings;
        }
    }  // namespace Data
}  // namespace Game
