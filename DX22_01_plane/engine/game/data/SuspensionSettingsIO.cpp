//インクルード=================================================
#include "SuspensionSettingsIO.h"

#include <algorithm>
#include <cmath>
#include <external/nlohmann/json.h>
#include <fstream>
#include <system_error>

namespace Game
{
    namespace Data
    {
        namespace
        {
            using Json = nlohmann::json;

            /// <summary>
            /// JSONから読み込んだ数値が有限値か確認し、調整可能範囲内へ制限する
            /// </summary>
            [[nodiscard]] float ClampFinite(float value, float minimum, float maximum, float fallback)
            {
                if (!std::isfinite(value))
                {
                    return fallback;
                }
                return std::clamp(value, minimum, maximum);
            }

            /// <summary>
            /// 前輪または後輪のJSONオブジェクトを設定構造体へ読み込む
            /// </summary>
            void ReadAxle(const Json& json, SuspensionAxleTuning& axle)
            {
                if (!json.is_object())
                {
                    return;
                }

                axle.springStiffness    = json.value("springStiffness", axle.springStiffness);
                axle.strokeLength       = json.value("strokeLength", axle.strokeLength);
                axle.compressionDamping = json.value("compressionDamping", axle.compressionDamping);
                axle.reboundDamping     = json.value("reboundDamping", axle.reboundDamping);
                axle.bumpStopStartRatio = json.value("bumpStopStartRatio", axle.bumpStopStartRatio);
                axle.bumpStopMaxForce   = json.value("bumpStopMaxForce", axle.bumpStopMaxForce);
                axle.maxForce           = json.value("maxForce", axle.maxForce);
            }

            /// <summary>
            /// JSONオブジェクトから1台分のサスペンション設定を読み込む
            /// </summary>
            [[nodiscard]] SuspensionTuningProfile ReadProfile(const Json& json)
            {
                // 項目が欠けているときも走行可能にするため、標準値を上書きしていく。
                SuspensionTuningProfile profile = SuspensionSettingsIO::DefaultProfile();
                if (!json.is_object())
                {
                    return profile;
                }

                if (const auto front = json.find("front"); front != json.end())
                {
                    ReadAxle(*front, profile.front);
                }
                if (const auto rear = json.find("rear"); rear != json.end())
                {
                    ReadAxle(*rear, profile.rear);
                }
                if (const auto antiRoll = json.find("antiRoll"); antiRoll != json.end() && antiRoll->is_object())
                {
                    profile.antiRoll.frontStiffness =
                        antiRoll->value("frontStiffness", profile.antiRoll.frontStiffness);
                    profile.antiRoll.rearStiffness = antiRoll->value("rearStiffness", profile.antiRoll.rearStiffness);
                    profile.antiRoll.maxForce      = antiRoll->value("maxForce", profile.antiRoll.maxForce);
                }

                return SuspensionSettingsIO::Sanitize(profile);
            }

            /// <summary>
            /// 1アクスル分の設定を保存用JSONオブジェクトへ変換する
            /// </summary>
            [[nodiscard]] Json WriteAxle(const SuspensionAxleTuning& axle)
            {
                return Json {
                    {"springStiffness", axle.springStiffness},
                    {"strokeLength", axle.strokeLength},
                    {"compressionDamping", axle.compressionDamping},
                    {"reboundDamping", axle.reboundDamping},
                    {"bumpStopStartRatio", axle.bumpStopStartRatio},
                    {"bumpStopMaxForce", axle.bumpStopMaxForce},
                    {"maxForce", axle.maxForce},
                };
            }

            /// <summary>
            /// 1台分のサスペンション設定を保存用JSONオブジェクトへ変換する
            /// </summary>
            [[nodiscard]] Json WriteProfile(const SuspensionTuningProfile& profile)
            {
                return Json {
                    {"front", WriteAxle(profile.front)},
                    {"rear", WriteAxle(profile.rear)},
                    {"antiRoll",
                     {
                         {"frontStiffness", profile.antiRoll.frontStiffness},
                         {"rearStiffness", profile.antiRoll.rearStiffness},
                         {"maxForce", profile.antiRoll.maxForce},
                     }},
                };
            }
        }  // namespace

        /// <summary>
        /// ゲームが使用する標準サスペンション設定を生成する
        /// </summary>
        SuspensionTuningProfile SuspensionSettingsIO::DefaultProfile()
        {
            SuspensionTuningProfile profile;
            profile.front.strokeLength = SuspensionAxleTuning::DEFAULT_FRONT_STROKE_LENGTH;
            profile.rear.strokeLength  = SuspensionAxleTuning::DEFAULT_REAR_STROKE_LENGTH;
            return profile;
        }

        /// <summary>
        /// 読み込み値やUI入力値を、ゲームで許可している調整範囲内へ補正する
        /// </summary>
        SuspensionTuningProfile SuspensionSettingsIO::Sanitize(const SuspensionTuningProfile& profile)
        {
            const SuspensionTuningProfile defaults = DefaultProfile();
            SuspensionTuningProfile sanitized      = profile;
            sanitized.version                      = SuspensionTuningProfile::CURRENT_VERSION;

            const auto sanitizeAxle = [](SuspensionAxleTuning& axle, const SuspensionAxleTuning& fallback)
            {
                axle.springStiffness = ClampFinite(axle.springStiffness, 100.0f, 5000.0f, fallback.springStiffness);
                axle.strokeLength = ClampFinite(axle.strokeLength,
                                                SuspensionAxleTuning::MIN_STROKE_LENGTH,
                                                SuspensionAxleTuning::MAX_STROKE_LENGTH,
                                                fallback.strokeLength);
                axle.compressionDamping =
                    ClampFinite(axle.compressionDamping, 0.0f, 1000.0f, fallback.compressionDamping);
                axle.reboundDamping = ClampFinite(axle.reboundDamping, 0.0f, 1500.0f, fallback.reboundDamping);
                axle.bumpStopStartRatio =
                    ClampFinite(axle.bumpStopStartRatio, 0.5f, 0.95f, fallback.bumpStopStartRatio);
                axle.bumpStopMaxForce = ClampFinite(axle.bumpStopMaxForce, 0.0f, 10000.0f, fallback.bumpStopMaxForce);
                axle.maxForce         = ClampFinite(axle.maxForce, 100.0f, 20000.0f, fallback.maxForce);
            };

            sanitizeAxle(sanitized.front, defaults.front);
            sanitizeAxle(sanitized.rear, defaults.rear);
            sanitized.antiRoll.frontStiffness =
                ClampFinite(sanitized.antiRoll.frontStiffness, 0.0f, 2000.0f, defaults.antiRoll.frontStiffness);
            sanitized.antiRoll.rearStiffness =
                ClampFinite(sanitized.antiRoll.rearStiffness, 0.0f, 2000.0f, defaults.antiRoll.rearStiffness);
            sanitized.antiRoll.maxForce =
                ClampFinite(sanitized.antiRoll.maxForce, 0.0f, 5000.0f, defaults.antiRoll.maxForce);
            return sanitized;
        }

        /// <summary>
        /// 初回起動用の3スロットを生成する
        /// </summary>
        SuspensionPresetCollection SuspensionSettingsIO::DefaultPresets()
        {
            SuspensionPresetCollection collection;
            for (std::size_t index = 0; index < collection.presets.size(); ++index)
            {
                collection.presets[index].used    = index == 0;
                collection.presets[index].name    = "プリセット " + std::to_string(index + 1);
                collection.presets[index].profile = DefaultProfile();
            }
            return collection;
        }

        /// <summary>
        /// プリセット番号、名前、各調整値を安全な状態へ補正する
        /// </summary>
        SuspensionPresetCollection SuspensionSettingsIO::Sanitize(const SuspensionPresetCollection& collection)
        {
            SuspensionPresetCollection sanitized = collection;
            sanitized.version                    = SuspensionPresetCollection::CURRENT_VERSION;

            bool hasUsedPreset = false;
            for (std::size_t index = 0; index < sanitized.presets.size(); ++index)
            {
                SuspensionPresetSlot& slot = sanitized.presets[index];
                slot.profile               = Sanitize(slot.profile);
                if (slot.name.empty())
                {
                    slot.name = "プリセット " + std::to_string(index + 1);
                }
                if (slot.name.size() > 32)
                {
                    slot.name.resize(32);
                }
                hasUsedPreset |= slot.used;
            }

            // タイムアタックで必ず使用できる設定を1つ確保する。
            if (!hasUsedPreset)
            {
                sanitized.presets[0].used = true;
            }

            sanitized.activePresetIndex = std::min(sanitized.activePresetIndex, sanitized.presets.size() - 1);
            if (!sanitized.presets[sanitized.activePresetIndex].used)
            {
                for (std::size_t index = 0; index < sanitized.presets.size(); ++index)
                {
                    if (sanitized.presets[index].used)
                    {
                        sanitized.activePresetIndex = index;
                        break;
                    }
                }
            }
            return sanitized;
        }

        /// <summary>
        /// JSONファイルから3つのプリセットを読み込む
        /// </summary>
        /// <remarks>従来の単一設定JSONはプリセット1へ自動移行して読み込む。</remarks>
        SuspensionSettingsLoadResult SuspensionSettingsIO::Load(const std::filesystem::path& filePath)
        {
            SuspensionSettingsLoadResult result;
            result.collection = DefaultPresets();

            std::ifstream file(filePath);
            if (!file)
            {
                result.message = "設定ファイルが見つからないため、初期プリセットを適用しました。";
                return result;
            }

            try
            {
                Json root;
                file >> root;
                if (!root.is_object())
                {
                    result.message = "設定JSONの形式が正しくないため、初期プリセットを適用しました。";
                    return result;
                }

                const int version = root.value("version", 1);
                if (version < 1 || version > SuspensionPresetCollection::CURRENT_VERSION)
                {
                    result.message = "未対応の設定バージョンのため、初期プリセットを適用しました。";
                    return result;
                }

                const auto presetsJson = root.find("presets");
                if (presetsJson != root.end() && presetsJson->is_array())
                {
                    SuspensionPresetCollection loaded = DefaultPresets();
                    loaded.version                    = SuspensionPresetCollection::CURRENT_VERSION;
                    const int activeIndex             = root.value("activePresetIndex", 0);
                    loaded.activePresetIndex          = activeIndex < 0 ? 0 : static_cast<std::size_t>(activeIndex);

                    const std::size_t count = std::min(loaded.presets.size(), presetsJson->size());
                    for (std::size_t index = 0; index < count; ++index)
                    {
                        const Json& presetJson = (*presetsJson)[index];
                        if (!presetJson.is_object())
                        {
                            loaded.presets[index].used = false;
                            continue;
                        }

                        SuspensionPresetSlot& slot = loaded.presets[index];
                        slot.used                  = presetJson.value("used", false);
                        slot.name                  = presetJson.value("name", slot.name);
                        if (const auto settings = presetJson.find("settings"); settings != presetJson.end())
                        {
                            slot.profile = ReadProfile(*settings);
                        }
                    }

                    result.collection = Sanitize(loaded);
                    result.succeeded  = true;
                    result.migratedLegacyFormat = version < SuspensionPresetCollection::CURRENT_VERSION;
                    result.message = result.migratedLegacyFormat
                                         ? "旧バージョンのプリセットへ標準ストロークを追加して読み込みました。"
                                         : "サスペンションのプリセットを読み込みました。";
                    return result;
                }

                // 旧形式にはfront/rear/antiRollがルート直下にある。
                if (root.find("front") != root.end() || root.find("rear") != root.end()
                    || root.find("antiRoll") != root.end())
                {
                    result.collection.presets[0].profile = ReadProfile(root);
                    result.collection.presets[0].used    = true;
                    result.collection.activePresetIndex  = 0;
                    result.collection                    = Sanitize(result.collection);
                    result.succeeded                     = true;
                    result.migratedLegacyFormat          = true;
                    result.message = "旧形式の設定をプリセット1として読み込みました。保存すると新形式へ変換されます。";
                    return result;
                }

                result.message = "プリセットが見つからないため、初期プリセットを適用しました。";
            }
            catch (const std::exception& exception)
            {
                result.collection = DefaultPresets();
                result.message    = std::string("設定JSONの解析に失敗しました: ") + exception.what();
            }
            return result;
        }

        /// <summary>
        /// 3つのプリセットとアクティブ番号を、1つのJSONファイルへ保存する
        /// </summary>
        bool SuspensionSettingsIO::Save(const SuspensionPresetCollection& collection,
                                        const std::filesystem::path& filePath,
                                        std::string* errorMessage)
        {
            const SuspensionPresetCollection sanitized = Sanitize(collection);

            std::error_code directoryError;
            if (const std::filesystem::path parent = filePath.parent_path(); !parent.empty())
            {
                std::filesystem::create_directories(parent, directoryError);
            }
            if (directoryError)
            {
                if (errorMessage)
                {
                    *errorMessage = "設定フォルダを作成できませんでした: " + directoryError.message();
                }
                return false;
            }

            Json presets = Json::array();
            for (const SuspensionPresetSlot& slot : sanitized.presets)
            {
                presets.push_back(Json {
                    {"used", slot.used},
                    {"name", slot.name},
                    {"settings", WriteProfile(slot.profile)},
                });
            }

            const Json root {
                {"version", sanitized.version},
                {"activePresetIndex", sanitized.activePresetIndex},
                {"presets", std::move(presets)},
            };

            std::ofstream file(filePath, std::ios::trunc);
            if (!file)
            {
                if (errorMessage)
                {
                    *errorMessage = "設定ファイルを保存用に開けませんでした。";
                }
                return false;
            }

            file << root.dump(4) << '\n';
            file.close();
            if (!file)
            {
                if (errorMessage)
                {
                    *errorMessage = "設定ファイルの書き込み中に失敗しました。";
                }
                return false;
            }

            if (errorMessage)
            {
                errorMessage->clear();
            }
            return true;
        }
    }  // namespace Data
}  // namespace Game
