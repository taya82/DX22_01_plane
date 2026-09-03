#pragma once

#include <windows.h>

#include <fstream>
#include <iostream>
#include <mutex>
#include <my/observer_ptr.h>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "engine/common/StringConversion.h"

namespace System
{
    namespace Debug
    {
        /// <summary>
        /// <para>デバッグクラス</para>
        /// <para>コマンドでの操作やログ保存ができる</para>
        /// </summary>
        class DebugLogger
        {
        public:
            // ログ・メッセージボックスの文字色
            enum class LogColor
            {
                White,    // \033[37m  (デフォルト)
                Red,      // \033[31m
                Green,    // \033[32m
                Yellow,   // \033[33m
                Blue,     // \033[34m
                Magenta,  // \033[35m
                Cyan,     // \033[36m
            };

        public:
            static void StartCommandLineListener();
            static void ShutdownAndSaveLog();

            static void SaveLogToFile();  // ログをファイルに保存

        public:
            // --- ログ関連のメソッド ---

            /// <summary>
            /// 通常ログを出力 (色指定なし)
            /// </summary>
            template<typename... Args>
            static void Log(Args&&... args)
            {
                Log(LogColor::White, std::forward<Args>(args)...);
            }

            /// <summary>
            /// 通常ログを出力  (色指定あり)
            /// </summary>
            template<typename... Args>
            static void Log(LogColor color, Args&&... args)
            {
                std::ostringstream oss;
                oss << GetColorCode(color) << "[" << nowTime() << " INFO] ";
                PrintArgs(oss, std::forward<Args>(args)...);
                oss << "\033[m";
                std::string logMessage = oss.str();
#ifdef _DEBUG
                std::cout << logMessage << std::endl;
#endif
                AddToLogBuffer(logMessage);
            }

            /// <summary>
            /// 警告ログを出力
            /// </summary>
            template<typename... Args>
            static void Warn(Args&&... args)
            {
                std::ostringstream oss;
                oss << "\033[1;43;37m[" << nowTime() << " WARN] ";
                PrintArgs(oss, std::forward<Args>(args)...);
                oss << "\033[m";
                std::string logMessage = oss.str();
#ifdef _DEBUG
                std::cout << logMessage << std::endl;
#endif
                AddToLogBuffer(logMessage);
            }

            /// <summary>
            /// エラーログを出力
            /// </summary>
            template<typename... Args>
            static void Error(Args&&... args)
            {
                std::ostringstream oss;
                oss << "\033[1;41;37m[" << nowTime() << " ERROR] ";
                PrintArgs(oss, std::forward<Args>(args)...);
                oss << "\033[m";
                std::string logMessage = oss.str();
#ifdef _DEBUG
                std::cout << logMessage << std::endl;
#endif
                AddToLogBuffer(logMessage);
            }

            /// <summary>
            /// メッセージボックスと共に通常ログも出力 (色指定なし)
            /// </summary>
            template<typename... Args>
            static void LogToMessageBox(Args&&... args)
            {
                LogToMessageBox(LogColor::White, std::forward<Args>(args)...);
            }

            /// <summary>
            /// メッセージボックスと共に通常ログも出力 (色指定あり)
            /// </summary>
            template<typename... Args>
            static void LogToMessageBox(LogColor color, Args&&... args)
            {
                DebugMessageBox("Log", "INFO", GetColorCode(color), MB_ICONINFORMATION, std::forward<Args>(args)...);
            }

            /// <summary>
            /// メッセージボックスと共に警告ログも出力
            /// </summary>
            template<typename... Args>
            static void WarnToMessageBox(Args&&... args)
            {
                // 黄色, MSG: WARN, タイトル"Warn", 警告アイコン
                DebugMessageBox("Warn", "WARN", "\033[1;43;37m", MB_ICONWARNING, std::forward<Args>(args)...);
            }

            /// <summary>
            /// メッセージボックスと共にエラーログも出力
            /// </summary>
            template<typename... Args>
            static void ErrorToMessageBox(Args&&... args)
            {
                // 赤背景白文字, MSG: ERROR, タイトル"Error", エラーアイコン
                DebugMessageBox("Error", "ERROR", "\033[1;41;37m", MB_ICONERROR, std::forward<Args>(args)...);
            }

        private:
            static inline std::thread s_inputThread;
            static inline std::vector<std::string> s_logBuffer;  // ログを保存するバッファ
            static inline std::mutex s_logMutex;                 // ログバッファへのアクセスを保護

        private:
            DebugLogger() = delete;

            static void InputThread();
            static bool CommandHandler(const std::string& cmd);

            static void AddToLogBuffer(const std::string& message);              // ログバッファに追加
            static auto RemoveAnsiCodes(const std::string& str) -> std::string;  // ANSIエスケープコードを削除
            static auto Split(std::string str) -> std::vector<std::string>;      // コマンドの分割

            // LogColor → ANSIエスケープコード変換
            static const char* GetColorCode(LogColor color)
            {
                switch (color)
                {
                    case LogColor::Red:
                        return "\033[31m";
                    case LogColor::Green:
                        return "\033[32m";
                    case LogColor::Yellow:
                        return "\033[33m";
                    case LogColor::Blue:
                        return "\033[34m";
                    case LogColor::Magenta:
                        return "\033[35m";
                    case LogColor::Cyan:
                        return "\033[36m";
                    case LogColor::White:
                    default:
                        return "\033[37m";
                }
            }

            // --- ヘルパーゲッター ---

            static std::string nowTime();  // 現在の時間を取得

            // --- ヘルパーメソッド ---

            // 可変長引数を処理するヘルパー関数
            template<typename T>
            static void PrintArgs(std::ostringstream& oss, T&& arg)
            {
                oss << std::forward<T>(arg);
            }
            template<typename T, typename... Args>
            static void PrintArgs(std::ostringstream& oss, T&& arg, Args&&... args)
            {
                oss << std::forward<T>(arg);
                PrintArgs(oss, std::forward<Args>(args)...);
            }

            // メッセージボックス処理を共通化するヘルパー関数
            template<typename... Args>
            static void DebugMessageBox(const char* title,
                                        const char* label,
                                        const char* colorCode,
                                        UINT iconType,
                                        Args&&... args)
            {
                // 本文を作る
                std::ostringstream ossBody;
                PrintArgs(ossBody, std::forward<Args>(args)...);
                std::string bodyMessage = ossBody.str();

                // ログファイル・コンソール保存用に、時間やタグを付けた完全な文字列を作る
                std::ostringstream ossFull;
                ossFull << colorCode << "[" << nowTime() << " MSG: " << label << "] " << bodyMessage << "\033[m";
                std::string fullLogMessage = ossFull.str();

#ifdef _DEBUG
                std::cout << fullLogMessage << std::endl;
                std::string cleanBodyMessage = RemoveAnsiCodes(bodyMessage);

                const std::wstring wideBody  = Common::Utf8ToWideWinApi(cleanBodyMessage);
                const std::wstring wideTitle = Common::Utf8ToWideWinApi(title);
                MessageBoxW(nullptr, wideBody.c_str(), wideTitle.c_str(), MB_OK | iconType);
#endif
                AddToLogBuffer(fullLogMessage);
            }
        };
    }  // namespace Debug
}  // namespace System
