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
            // 保存時に初期化子で指定したキー順を維持する。
            using Json = nlohmann::ordered_json;

            /// <summary>
            /// 数値が有限値であるか確認し、指定された範囲内に制限する
            /// </summary>
            /// <param name="value">評価および制限を行う対象の数値</param>
            /// <param name="minimum">許容される最小値</param>
            /// <param name="maximum">許容される最大値</param>
            /// <param name="fallback">valueが有限値でなかった場合に返す代替値</param>
            /// <returns>制限された数値、または代替値</returns>
            [[nodiscard]] float ClampFinite(float value, float minimum, float maximum, float fallback)
            {
                if (!std::isfinite(value))
                {
                    return fallback;
                }
                return std::clamp(value, minimum, maximum);
            }

            /// <summary>
            /// 内部値の0～maximumを、保存用の1～20段階へ変換して最も近い整数に丸める
            /// </summary>
            /// <param name="value">変換する内部値（有限値かつ0～maximumの範囲に補正済みであること）</param>
            /// <param name="maximum">レベル20に対応する内部値の最大値（正の有限値）</param>
            /// <returns>内部値に対応する1～20の整数レベル</returns>
            int WriteLevel(float value, float maximum)
            {
                return 1 + static_cast<int>(std::lround(value / maximum * 19.0f));
            }

            /// <summary>
            /// JSONのレベルを1～20に制限して整数に丸め、内部値の0～maximumへ変換する
            /// </summary>
            /// <param name="json">レベルを読み込むJSONオブジェクト</param>
            /// <param name="key">読み込むレベルのキー名（存在する場合は数値型であること）</param>
            /// <param name="maximum">レベル20に対応する内部値の最大値（正の有限値）</param>
            /// <param name="fallback">キー欠落時や非有限値の代わりに使う内部値（有限値かつ0～maximumの範囲）</param>
            /// <returns>レベルに対応する内部値。キー欠落時はfallbackをそのまま返し、非有限値の場合はfallbackを最も近いレベルへ丸めて変換する</returns>
            float ReadLevel(const Json& json, const char* key, float maximum, float fallback)
            {
                if (!json.contains(key))
                {
                    return fallback;
                }
                const float level = ClampFinite(json.at(key).get<float>(),
                                                1.0f,
                                                20.0f,
                                                static_cast<float>(WriteLevel(fallback, maximum)));
                return (static_cast<float>(std::lround(level)) - 1.0f) / 19.0f * maximum;
            }

            /// <summary>
            /// 前輪または後輪のJSONオブジェクトを設定構造体へ読み込む
            /// </summary>
            /// <param name="json">読み込むJSONオブジェクト</param>
            /// <param name="axle">読み込ます設定構造体</param>
            void ReadAxle(const Json& json, SuspensionAxleTuning& axle, int version)
            {
                if (!json.is_object())
                {
                    return;
                }

                axle.strokeLength = version >= 3 ? json.value("strokeLengthMm", axle.strokeLength * 1000.0f) / 1000.0f
                                                 : json.value("strokeLength", axle.strokeLength);
                if (version < 4)
                {
                    axle.springStiffness    = json.value("springStiffness", axle.springStiffness);
                    axle.compressionDamping = json.value("compressionDamping", axle.compressionDamping);
                    axle.reboundDamping     = json.value("reboundDamping", axle.reboundDamping);
                    axle.bumpStopStartRatio = json.value("bumpStopStartRatio", axle.bumpStopStartRatio);
                    axle.bumpStopMaxForce   = json.value("bumpStopMaxForce", axle.bumpStopMaxForce);
                }
                axle.maxForce = json.value("maxForce", axle.maxForce);
                if (version >= 4)
                {
                    axle.springStiffness    = json.value("springRateNPerMm", axle.springStiffness / 1000.0f) * 1000.0f;
                    axle.compressionDamping = ReadLevel(json, "compressionLevel", 1000.0f, axle.compressionDamping);
                    axle.reboundDamping     = ReadLevel(json, "reboundLevel", 1500.0f, axle.reboundDamping);
                    axle.bumpStopMaxForce   = ReadLevel(json, "bumpRubberLevel", 10000.0f, axle.bumpStopMaxForce);
                    // ストロークを先に制限し、クリアランスの換算と最終的なストロークを一致させる。
                    axle.strokeLength = ClampFinite(axle.strokeLength,
                                                    SuspensionAxleTuning::MIN_STROKE_LENGTH,
                                                    SuspensionAxleTuning::MAX_STROKE_LENGTH,
                                                    SuspensionAxleTuning {}.strokeLength);
                    if (json.contains("bumpStopClearanceMm"))
                    {
                        axle.bumpStopStartRatio =
                            json.at("bumpStopClearanceMm").get<float>() / (axle.strokeLength * 1000.0f);
                    }
                }
            }

            /// <summary>
            /// JSONオブジェクトから1台分のサスペンション設定を読み込む
            /// </summary>
            /// <param name="json">読み込むJSONオブジェクト</param>
            /// <returns>JSONオブジェクトから読み込んだサスペンション設定</returns>
            [[nodiscard]] SuspensionTuningProfile ReadProfile(const Json& json, int version)
            {
                // 項目が欠けているときも走行可能にするため、標準値を上書きしていく。
                SuspensionTuningProfile profile = SuspensionSettingsIO::GetDefaultProfile();
                if (!json.is_object())
                {
                    return profile;
                }

                if (const auto front = json.find("front"); front != json.end())
                {
                    ReadAxle(*front, profile.front, version);
                }

                if (const auto rear = json.find("rear"); rear != json.end())
                {
                    ReadAxle(*rear, profile.rear, version);
                }

                if (const auto antiRoll = json.find("antiRoll"); antiRoll != json.end() && antiRoll->is_object())
                {
                    if (version >= 3)
                    {
                        profile.antiRoll.frontStiffness =
                            ReadLevel(*antiRoll, "frontLevel", 2000.0f, profile.antiRoll.frontStiffness);
                        profile.antiRoll.rearStiffness =
                            ReadLevel(*antiRoll, "rearLevel", 2000.0f, profile.antiRoll.rearStiffness);
                    }
                    else
                    {
                        profile.antiRoll.frontStiffness =
                            antiRoll->value("frontStiffness", profile.antiRoll.frontStiffness);
                        profile.antiRoll.rearStiffness =
                            antiRoll->value("rearStiffness", profile.antiRoll.rearStiffness);
                    }

                    profile.antiRoll.maxForce = antiRoll->value("maxForce", profile.antiRoll.maxForce);
                }

                return SuspensionSettingsIO::Sanitize(profile);
            }

            /// <summary>
            /// 1アクスル分の設定を保存用JSONオブジェクトへ変換する
            /// </summary>
            /// <param name="axle">変換する1アクスル分の設定</param>
            /// <returns>変換したJSONオブジェクト</returns>
            [[nodiscard]] Json WriteAxle(const SuspensionAxleTuning& axle)
            {
                return Json {
                    // doubleで丸め、floatの誤差をJSONへそのまま露出させない。
                    {"springRateNPerMm", std::round(static_cast<double>(axle.springStiffness) / 100.0) / 10.0},
                    {"strokeLengthMm", std::lround(axle.strokeLength * 1000.0f)},
                    {"compressionLevel", WriteLevel(axle.compressionDamping, 1000.0f)},
                    {"reboundLevel", WriteLevel(axle.reboundDamping, 1500.0f)},
                    {"bumpStopClearanceMm", std::lround(axle.bumpStopStartRatio * axle.strokeLength * 1000.0f)},
                    {"bumpRubberLevel", WriteLevel(axle.bumpStopMaxForce, 10000.0f)},
                    {"maxForce", axle.maxForce},
                };
            }

            /// <summary>
            /// 1台分のサスペンション設定を保存用JSONオブジェクトへ変換する
            /// </summary>
            /// <param name="profile">変換する1台分のサスペンション設定</param>
            /// <returns>変換したJSONオブジェクト</returns>
            [[nodiscard]] Json WriteProfile(const SuspensionTuningProfile& profile)
            {
                return Json {
                    {"front", WriteAxle(profile.front)},
                    {"rear", WriteAxle(profile.rear)},
                    {"antiRoll",
                     {
                         {"frontLevel", WriteLevel(profile.antiRoll.frontStiffness, 2000.0f)},
                         {"rearLevel", WriteLevel(profile.antiRoll.rearStiffness, 2000.0f)},
                         {"maxForce", profile.antiRoll.maxForce},
                     }},
                };
            }
        }  // namespace

        /// <summary>
        /// JSONファイルから3つのプリセットを読み込む
        /// </summary>
        /// <param name="filePath">ロードするJSONファイルのパス</param>
        /// <returns>従来の単一設定JSONはプリセット1へ自動移行して読み込む</returns>
        SuspensionSettingsLoadResult SuspensionSettingsIO::Load(const std::filesystem::path& filePath)
        {
            SuspensionSettingsLoadResult result;
            result.collection = GetDefaultPresets();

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
                    SuspensionPresetCollection loaded = GetDefaultPresets();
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
                            slot.profile = ReadProfile(*settings, version);
                        }
                    }

                    result.collection           = Sanitize(loaded);
                    result.succeeded            = true;
                    result.migratedLegacyFormat = version < SuspensionPresetCollection::CURRENT_VERSION;
                    result.message =
                        result.migratedLegacyFormat
                            ? "旧バージョンのプリセットを読み込みました。保存するとmm・段階表示の新形式へ変換されます。"
                            : "サスペンションのプリセットを読み込みました。";
                    return result;
                }

                // 旧形式にはfront/rear/antiRollがルート直下にある。
                if (root.find("front") != root.end() || root.find("rear") != root.end()
                    || root.find("antiRoll") != root.end())
                {
                    result.collection.presets[0].profile = ReadProfile(root, version);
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
                result.collection = GetDefaultPresets();
                result.message    = std::string("設定JSONの解析に失敗しました: ") + exception.what();
            }
            return result;
        }

        /// <summary>
        /// 3つのプリセットとアクティブ番号を、1つのJSONファイルへ保存する
        /// </summary>
        /// <param name="collection">保存するプリセットコレクション</param>
        /// <param name="filePath">保存先のJSONファイルのパス</param>
        /// <param name="errorMessage">エラーメッセージの出力先（省略可能）</param>
        /// <returns>保存に成功した場合はtrue、失敗した場合はfalseを返す</returns>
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

        /// <summary>
        /// 読み込み値やUI入力値を、ゲームで許可している調整範囲内へ補正する
        /// </summary>
        /// <param name="profile">補正するサスペンション調整プロファイル</param>
        /// <returns>補正後のサスペンション調整プロファイル</returns>
        SuspensionTuningProfile SuspensionSettingsIO::Sanitize(const SuspensionTuningProfile& profile)
        {
            const SuspensionTuningProfile defaults = GetDefaultProfile();
            SuspensionTuningProfile sanitized      = profile;
            sanitized.version                      = SuspensionTuningProfile::CURRENT_VERSION;

            const auto sanitizeAxle = [](SuspensionAxleTuning& axle, const SuspensionAxleTuning& fallback)
            {
                axle.springStiffness = ClampFinite(axle.springStiffness, 100.0f, 5000.0f, fallback.springStiffness);
                axle.strokeLength    = ClampFinite(axle.strokeLength,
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
        /// プリセット番号、名前、各調整値を安全な状態へ補正する
        /// </summary>
        /// <param name="collection">補正するプリセットコレクション</param>
        /// <returns>補正後のプリセットコレクション</returns>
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
        /// ゲームが使用する標準サスペンション設定を生成する
        /// </summary>
        /// <returns>デフォルトのサスペンション設定</returns>
        SuspensionTuningProfile SuspensionSettingsIO::GetDefaultProfile()
        {
            return {};
        }

        /// <summary>
        /// 初回起動用の3スロットを生成する
        /// </summary>
        ///　<returns>デフォルトのプリセット</returns>
        SuspensionPresetCollection SuspensionSettingsIO::GetDefaultPresets()
        {
            SuspensionPresetCollection collection;
            for (std::size_t index = 0; index < collection.presets.size(); ++index)
            {
                collection.presets[index].used    = index == 0;
                collection.presets[index].name    = "プリセット " + std::to_string(index + 1);
                collection.presets[index].profile = GetDefaultProfile();
            }
            return collection;
        }
    }  // namespace Data
}  // namespace Game
