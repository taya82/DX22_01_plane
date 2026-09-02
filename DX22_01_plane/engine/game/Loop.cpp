//インクルード=================================================
#include "Loop.h"

#include "engine/System/Debug/DebugLogger.h"
#include "engine/System/Debug/DebugPrimitive.h"
#include "engine/common/FixedStep.h"
#include "engine/common/SingletonLocator.h"
#include "engine/system/Window.h"
#include "engine/system/render/RenderPipeline.h"
#include "engine/system/render/RenderSystem.h"
#include "engine/system/ui/ImGuiLayer.h"

// API
#include "engine/api/AudioManagerAPI.h"
#include "engine/api/InputManagerAPI.h"
#include "engine/api/PhysicsManagerAPI.h"
#include "engine/api/SceneManagerAPI.h"
#include "engine/api/TimerAPI.h"

using namespace System;
using namespace System::Render;
using namespace System::UI;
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

        ImGuiLayer::Initialize(Window::GetWindow(), RenderSystem::GetDevice(), RenderSystem::GetDeviceContext());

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

        ImGuiLayer::Shutdown();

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
        DebugPrimitive::Init();
        DebugLogger::StartCommandLineListener();
    }

    /// <summary>
    /// デバッグ機能の終了処理を行う内部関数
    /// </summary>
    void Loop::FinalizeDebug()
    {
        DebugLogger::ShutdownAndSaveLog();
        DebugPrimitive::Uninit();
    }

    /// <summary>
    /// ゲーム全体の更新を行う内部関数
    /// </summary>
    void Loop::Update()
    {
        API::Input().Update();
        API::Audio().Update(API::Timer().GetDeltaTime());

        {
            // 固定更新の回数を計算
            const int fixedUpdateCount = Common::CalculateFixedUpdateCount(API::Timer().GetDeltaTime(),
                                                                           Utility::Timer::FIXED_DELTA_TIME,
                                                                           MAX_STEPS,
                                                                           s_accumulator);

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

        ImGuiLayer::Render();

        RenderPipeline::End();
    }
}  // namespace Game
