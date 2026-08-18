//インクルード=================================================
#include "DebugLogger.h"

#include <ctime>
#include <regex>

namespace System
{
    namespace Debug
    {
        /// <summary>
        /// インプットスレッドの生成
        /// </summary>
        void DebugLogger::StartCommandLineListener()
        {
#ifdef _DEBUG
            s_inputThread = std::thread(
                []()
                {
                    DebugLogger::InputThread();
                });
#endif
        }

        /// <summary>
        /// インプットスレッドの終了とログ保存の確認
        /// </summary>
        void DebugLogger::ShutdownAndSaveLog()
        {
#ifdef _DEBUG
            if (s_inputThread.joinable())
            {
                s_inputThread.detach();
            }

            int sts = MessageBoxW(nullptr, L"ログを保存しますか？", L"確認", MB_YESNO);

            if (sts == IDYES)
            {
                SaveLogToFile();
                MessageBoxW(
                    nullptr, L"ログ保存の実行結果を確認してからOKを押してください。", L"確認", MB_OK);
            }
#endif
        }

        /// <summary>
        /// ログをファイルに書き出す
        /// </summary>
        void DebugLogger::SaveLogToFile()
        {
            std::lock_guard<std::mutex> lock(s_logMutex);

            // ログファイル名を生成（タイムスタンプ付き）
            std::time_t now = std::time(nullptr);
            std::tm localTime;
            localtime_s(&localTime, &now);
            char filename[64];
            std::strftime(filename, sizeof(filename), "logs/log_%Y%m%d_%H%M%S.txt", &localTime);

            // ファイルを開く
            std::ofstream logFile(filename);
            if (!logFile.is_open())
            {
                std::cerr << "ログファイルを開けませんでした: " << filename << std::endl;
                return;
            }

            // ログバッファの内容をファイルに書き込む
            for (const auto& log : s_logBuffer)
            {
                // ANSIエスケープコードを削除してから書き込む
                logFile << RemoveAnsiCodes(log) << std::endl;
            }

            logFile.close();
            std::cout << "\033[32mログファイルを保存しました: " << filename << "\033[m" << std::endl;
        }

        /// <summary>
        /// コンソールからのコマンド入力を処理するスレッド関数
        /// </summary>
        void DebugLogger::InputThread()
        {
            std::string cmd;
            while (true)
            {
                std::getline(std::cin, cmd);

                if (CommandHandler(cmd))
                {
                    Log("コマンドが正常に処理されました: ", cmd);
                }
                else
                {
                    Warn("不明なコマンドが入力されました: ", cmd);
                }
            }
        }

        /// <summary>
        /// ログバッファに追加を行う内部関数
        /// </summary>
        /// <param name="message">追加するログメッセージ</param>
        void DebugLogger::AddToLogBuffer(const std::string& message)
        {
            std::lock_guard<std::mutex> lock(s_logMutex);
            s_logBuffer.emplace_back(message);
        }

        /// <summary>
        /// 現在の時間を "HH:MM:SS" 形式で取得する内部関数
        /// </summary>
        /// <returns>現在の時間の文字列</returns>
        std::string DebugLogger::nowTime()
        {
            std::time_t now = std::time(nullptr);
            std::tm localTime;
            localtime_s(&localTime, &now);
            char time[16];
            std::strftime(time, sizeof(time), "%H:%M:%S", &localTime);

            return std::string(time);
        }

        /// <summary>
        /// ANSIエスケープコードを削除する内部関数
        /// </summary>
        /// <param name="str">ANSIエスケープコードを含む文字列</param>
        /// <returns>ANSIエスケープコードを削除した文字列</returns>
        std::string DebugLogger::RemoveAnsiCodes(const std::string& str)
        {
            // ANSIエスケープコードを削除する正規表現
            std::regex ansiRegex("\033\\[[0-9;]*m");
            return std::regex_replace(str, ansiRegex, "");
        }

        /// <summary>
        /// コマンドをスペースで分割する内部関数
        /// </summary>
        /// <param name="str">スペースで分割するコマンド文字列</param>
        /// <returns>スペースで分割されたコマンドの引数のリスト</returns>
        std::vector<std::string> DebugLogger::Split(std::string str)
        {
            int first = 0;
            int last  = static_cast<int>(str.find_first_of(' '));

            std::vector<std::string> result;

            while (first < str.size())
            {
                std::string subStr(str, first, last - first);

                result.emplace_back(subStr);

                first = last + 1;
                last  = static_cast<int>(str.find_first_of(' ', first));

                if (last == std::string::npos)
                {
                    last = static_cast<int>(str.size());
                }
            }

            return result;
        }

        /// <summary>
        /// コマンドの処理を行う内部関数
        /// </summary>
        /// <param name="cmd">処理するコマンド文字列</param>
        /// <returns>コマンドが正常に処理されたかどうか</returns>
        bool DebugLogger::CommandHandler(const std::string& cmd)
        {
            std::vector<std::string> args = Split(cmd);

            if (args.size() <= 0)
            {
                Warn("コマンドを入力してください。");
                return false;
            }

            else if (args[0] == "savelog")
            {
                SaveLogToFile();
                Log("ログをファイルに保存しました。");
            }
            else if (args[0] == "help")
            {
                Log("利用可能なコマンド一覧:");
                Log("  savelog                   - ログをファイルに保存します。");
                Log("  help                      - このヘルプメッセージを表示します。");
            }
            else
            {
                return false;
            }

            return true;
        }
    }  // namespace Debug
}  // namespace System
