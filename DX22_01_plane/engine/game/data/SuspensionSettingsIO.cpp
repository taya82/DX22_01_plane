#include "SuspensionSettingsIO.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <system_error>

#include "engine/utility/json.h"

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
            /// <param name="value">検証する値</param>
            /// <param name="minimum">許容する最小値</param>
            /// <param name="maximum">許容する最大値</param>
            /// <param name="fallback">NaNや無限大だった場合に使用する既定値</param>
            /// <returns>安全な範囲へ補正した値</returns>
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
            /// <remarks>存在しない項目には、引数axleが保持している既定値を使用する</remarks>
            /// <param name="json">frontまたはrearのJSONオブジェクト</param>
            /// <param name="axle">読み込み先のアクスル設定</param>
            void ReadAxle(const Json& json, SuspensionAxleTuning& axle)
            {
                if (!json.is_object())
                {
                    return;
                }

                axle.springStiffness    = json.value("springStiffness", axle.springStiffness);
                axle.compressionDamping = json.value("compressionDamping", axle.compressionDamping);
                axle.reboundDamping     = json.value("reboundDamping", axle.reboundDamping);
                axle.bumpStopStartRatio = json.value("bumpStopStartRatio", axle.bumpStopStartRatio);
                axle.bumpStopMaxForce   = json.value("bumpStopMaxForce", axle.bumpStopMaxForce);
                axle.maxForce           = json.value("maxForce", axle.maxForce);
            }

            /// <summary>
            /// 1アクスル分の設定を保存用JSONオブジェクトへ変換する
            /// </summary>
            /// <param name="axle">保存するアクスル設定</param>
            /// <returns>アクスル設定を格納したJSONオブジェクト</returns>
            [[nodiscard]] Json WriteAxle(const SuspensionAxleTuning& axle)
            {
                return Json {
                    {"springStiffness", axle.springStiffness},
                    {"compressionDamping", axle.compressionDamping},
                    {"reboundDamping", axle.reboundDamping},
                    {"bumpStopStartRatio", axle.bumpStopStartRatio},
                    {"bumpStopMaxForce", axle.bumpStopMaxForce},
                    {"maxForce", axle.maxForce},
                };
            }
        }  // namespace

        /// <summary>
        /// ゲームが使用する標準サスペンション設定を生成する
        /// </summary>
        /// <returns>各構造体の初期値で構成されたプロフィール</returns>
        SuspensionTuningProfile SuspensionSettingsIO::DefaultProfile()
        {
            return {};
        }

        /// <summary>
        /// 読み込み値やUI入力値を、ゲームで許可している調整範囲内へ補正する
        /// </summary>
        /// <param name="profile">補正前のプロフィール</param>
        /// <returns>NaN、無限大、範囲外の値を補正したプロフィール</returns>
        SuspensionTuningProfile SuspensionSettingsIO::Sanitize(const SuspensionTuningProfile& profile)
        {
            // 不正な浮動小数点値が含まれていた場合に戻せるよう、標準値を用意する。
            const SuspensionTuningProfile defaults = DefaultProfile();
            SuspensionTuningProfile sanitized      = profile;

            // 保存データを書き直す際は、必ず現在対応しているバージョンとして扱う。
            sanitized.version                      = SuspensionTuningProfile::CURRENT_VERSION;

            // 前後輪で同じ調整範囲を使うため、共通の補正処理としてまとめる。
            const auto sanitizeAxle = [](SuspensionAxleTuning& axle, const SuspensionAxleTuning& fallback)
            {
                axle.springStiffness = ClampFinite(axle.springStiffness, 100.0f, 5000.0f, fallback.springStiffness);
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
        /// JSONファイルからサスペンション設定を読み込む
        /// </summary>
        /// <remarks>
        /// ファイルが存在しない、JSONが壊れている、未対応バージョンの場合は、
        /// エラー内容とともに標準設定を返す。
        /// </remarks>
        /// <param name="filePath">読み込むJSONファイルのパス</param>
        /// <returns>設定、成功状態、画面表示用メッセージを含む結果</returns>
        SuspensionSettingsLoadResult SuspensionSettingsIO::Load(const std::filesystem::path& filePath)
        {
            // 途中で失敗しても使用可能な設定を返せるよう、標準値から開始する。
            SuspensionSettingsLoadResult result;
            result.profile = DefaultProfile();

            // ファイルを読み取り専用で開く。存在しない場合は標準値をそのまま返す。
            std::ifstream file(filePath);
            if (!file)
            {
                result.message = "Settings file was not found. Defaults were applied.";
                return result;
            }

            try
            {
                // ファイル全体を解析し、最上位がJSONオブジェクトであることを確認する。
                Json root;
                file >> root;
                if (!root.is_object())
                {
                    result.message = "Settings JSON root must be an object. Defaults were applied.";
                    return result;
                }

                // 保存形式が変わったとき、異なる形式を誤って解釈しないよう検査する。
                const int version = root.value("version", SuspensionTuningProfile::CURRENT_VERSION);
                if (version != SuspensionTuningProfile::CURRENT_VERSION)
                {
                    result.message = "Unsupported settings version. Defaults were applied.";
                    return result;
                }

                // 欠けている項目には標準値を残し、存在する項目だけを上書きする。
                SuspensionTuningProfile loaded = DefaultProfile();
                loaded.version                 = version;
                if (const auto front = root.find("front"); front != root.end())
                {
                    ReadAxle(*front, loaded.front);
                }
                if (const auto rear = root.find("rear"); rear != root.end())
                {
                    ReadAxle(*rear, loaded.rear);
                }
                if (const auto antiRoll = root.find("antiRoll"); antiRoll != root.end() && antiRoll->is_object())
                {
                    loaded.antiRoll.frontStiffness = antiRoll->value("frontStiffness", loaded.antiRoll.frontStiffness);
                    loaded.antiRoll.rearStiffness  = antiRoll->value("rearStiffness", loaded.antiRoll.rearStiffness);
                    loaded.antiRoll.maxForce       = antiRoll->value("maxForce", loaded.antiRoll.maxForce);
                }

                // 極端な値が書かれていても、物理計算へ渡す前に安全な範囲へ補正する。
                result.profile   = Sanitize(loaded);
                result.succeeded = true;
                result.message   = "Settings loaded.";
            }
            catch (const std::exception& exception)
            {
                result.profile = DefaultProfile();
                result.message = std::string("Failed to parse settings: ") + exception.what();
            }

            return result;
        }

        /// <summary>
        /// サスペンション設定を整形したJSONとして保存する
        /// </summary>
        /// <param name="profile">保存するプロフィール</param>
        /// <param name="filePath">保存先のJSONファイルパス</param>
        /// <param name="errorMessage">失敗理由を受け取る文字列。不要な場合はnullptr</param>
        /// <returns>保存に成功した場合はtrue、失敗した場合はfalse</returns>
        bool SuspensionSettingsIO::Save(const SuspensionTuningProfile& profile,
                                        const std::filesystem::path& filePath,
                                        std::string* errorMessage)
        {
            // UI以外から渡された場合にも、安全な値だけを書き出す。
            const SuspensionTuningProfile sanitized = Sanitize(profile);

            // 保存先フォルダが存在しない場合は、ファイルを開く前に作成する。
            std::error_code directoryError;
            if (const std::filesystem::path parent = filePath.parent_path(); !parent.empty())
            {
                std::filesystem::create_directories(parent, directoryError);
            }
            if (directoryError)
            {
                if (errorMessage)
                {
                    *errorMessage = "Failed to create settings directory: " + directoryError.message();
                }
                return false;
            }

            // 前輪、後輪、アンチロールを明確に分けた保存形式へ変換する。
            const Json root {
                {"version", sanitized.version},
                {"front", WriteAxle(sanitized.front)},
                {"rear", WriteAxle(sanitized.rear)},
                {"antiRoll",
                 {
                     {"frontStiffness", sanitized.antiRoll.frontStiffness},
                     {"rearStiffness", sanitized.antiRoll.rearStiffness},
                     {"maxForce", sanitized.antiRoll.maxForce},
                 }},
            };

            // 古い内容を残さないよう上書きし、4空白インデントで読みやすく保存する。
            std::ofstream file(filePath, std::ios::trunc);
            if (!file)
            {
                if (errorMessage)
                {
                    *errorMessage = "Failed to open settings file for writing.";
                }
                return false;
            }

            file << root.dump(4) << '\n';
            file.close();
            if (!file)
            {
                if (errorMessage)
                {
                    *errorMessage = "Failed while writing settings file.";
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
