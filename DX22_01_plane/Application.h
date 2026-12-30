#pragma once

#include <cstdint>

/// <summary>
/// アプリケーションクラス
/// </summary>
class Application
{
public:
    Application();
    ~Application();

    Application(const Application&)            = delete;
    Application& operator=(const Application&) = delete;

    void Run(uint32_t width, uint32_t height);

private:
    [[nodiscard]] static bool InitializeApp(uint32_t width, uint32_t height);  //初期化
    static void FinalizeApp();                                                 //終了処理
};