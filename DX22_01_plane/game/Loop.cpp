//インクルード=================================================
#include "Loop.h"

#include "System/Debug/DebugLogger.h"
#include "System/Debug/DebugUI.h"
#include "common/FixedStep.h"
#include "common/SingletonLocator.h"
#include "system/Window.h"
#include "system/render/RenderPipeline.h"
#include "system/render/RenderSystem.h"

// API
#include "api/AudioManagerAPI.h"
#include "api/InputManagerAPI.h"
#include "api/PhysicsManagerAPI.h"
#include "api/SceneManagerAPI.h"
#include "api/TimerAPI.h"

using namespace System;
using namespace System::Render;
using namespace System::Debug;

namespace Game
{
    /// <summary>
    /// ゲームのメインループの実行
    /// </summary>
    void Loop::Execute()
    {
        if (!Initialize())
        {
            return;
        }

        MSG msg = {};

        while (true)
        {
            if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
            {
                if (msg.message == WM_QUIT)
                {
                    break;
                }

                TranslateMessage(&msg);
                DispatchMessage(&msg);
                continue;
            }

            API::Timer().BeginFrame();

            Update();
            Draw();

            API::Timer().EndFrame();
        }

        Finalize();
    }

    /// <summary>
    /// ゲームループの初期化を行う内部関数
    /// </summary>
    bool Loop::Initialize()
    {
        bool result = InitializeDirectX();
        if (!result)
        {
            return false;
        }

        Common::AwakeAllSingletons();

        InitializeDebug();

        // FPSを設定
        API::Timer().SetTargetFPS(120);

        s_accumulator = 0.0f;

        return true;
    }

    /// <summary>
    /// ゲームループの終了処理を行う内部関数
    /// </summary>
    void Loop::Finalize()
    {
        FinalizeDebug();

        Common::DisposeAllSingletons();

        FinalizeDirectX();
    }

    /// <summary>
    /// DirectXの初期化を行う内部関数
    /// </summary>
    bool Loop::InitializeDirectX()
    {
        // DirectXの起動
        bool result = RenderSystem::BootDirectX();
        if (!result)
        {
            DebugLogger::ErrorToMessageBox("Failed to initialize DirectX.");
            return false;
        }
        // パイプラインの構築
        result = RenderPipeline::ConstructionPipeline();
        if (!result)
        {
            DebugLogger::ErrorToMessageBox("Failed to construct render pipeline.");
            RenderSystem::ShutdownDirectX();
            return false;
        }

        return true;
    }

    /// <summary>
    /// DirectXの終了処理を行う内部関数
    /// </summary>
    void Loop::FinalizeDirectX()
    {
        RenderPipeline::FinalizePipeline();
        RenderSystem::ShutdownDirectX();
    }

    /// <summary>
    /// デバッグ機能の初期化を行う内部関数
    /// </summary>
    void Loop::InitializeDebug()
    {
        DebugLogger::StartCommandLineListener();
        DebugUI::InitializeImGui(Window::window(), RenderSystem::device(), RenderSystem::deviceContext());
    }

    /// <summary>
    /// デバッグ機能の終了処理を行う内部関数
    /// </summary>
    void Loop::FinalizeDebug()
    {
        DebugUI::FinalizeImGui();
        DebugLogger::ShutdownAndSaveLog();
    }

    /// <summary>
    /// ゲーム全体の更新を行う内部関数
    /// </summary>
    void Loop::Update()
    {
        API::Input().Update();
        API::Audio().Update(API::Timer().deltaTime());

        {
            // 固定更新の回数を計算
            const int fixedUpdateCount = Common::CalculateFixedUpdateCount(API::Timer().deltaTime(),
                                                                           Utility::Timer::FIXED_DELTA_TIME,
                                                                           MAX_STEPS,
                                                                           s_accumulator);

            API::Physics().Update(fixedUpdateCount);
            API::Scene().Update(fixedUpdateCount);
        }
    }

    /// <summary>
    /// ゲームの描画を行う内部関数
    /// </summary>
    void Loop::Draw()
    {
        RenderPipeline::Begin();

        API::Scene().Draw();

        DebugUI::Render();

        RenderPipeline::End();
    }
}  // namespace Game
