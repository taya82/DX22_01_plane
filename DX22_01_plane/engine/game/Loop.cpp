//インクルード=================================================
#include "Loop.h"

#include "engine/System/Debug/DebugLogger.h"
#include "engine/System/Debug/DebugPrimitive.h"
#include "engine/common/FixedStep.h"
#include "engine/common/SingletonLocator.h"
#include "engine/game/scene/SceneTypes.h"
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

        System::UI::ImGuiLayer::Initialize(System::Window::GetWindow(),
                                           System::Render::RenderSystem::GetDevice(),
                                           System::Render::RenderSystem::GetDeviceContext());

        InitializeDebug();

        // FPSを設定
        API::Timer().SetTargetFPS(120);

        s_accumulator = 0.0f;

        API::Scene().AddScene(Game::Scene::TITLE_SCENE);

        return true;
    }

    /// <summary>
    /// ゲームループの終了処理を行う内部関数
    /// </summary>
    void Loop::Finalize()
    {
        FinalizeDebug();

        Common::DisposeAllSingletons();

        System::UI::ImGuiLayer::Shutdown();

        FinalizeDirectX();
    }

    /// <summary>
    /// DirectXの初期化を行う内部関数
    /// </summary>
    bool Loop::InitializeDirectX()
    {
        // DirectXの起動
        bool result = System::Render::RenderSystem::BootDirectX();
        if (!result)
        {
            System::Debug::DebugLogger::ErrorToMessageBox("Failed to initialize DirectX.");
            return false;
        }
        // パイプラインの構築
        result = System::Render::RenderPipeline::ConstructionPipeline();
        if (!result)
        {
            System::Debug::DebugLogger::ErrorToMessageBox("Failed to construct render pipeline.");
            System::Render::RenderSystem::ShutdownDirectX();
            return false;
        }

        return true;
    }

    /// <summary>
    /// DirectXの終了処理を行う内部関数
    /// </summary>
    void Loop::FinalizeDirectX()
    {
        System::Render::RenderPipeline::FinalizePipeline();
        System::Render::RenderSystem::ShutdownDirectX();
    }

    /// <summary>
    /// デバッグ機能の初期化を行う内部関数
    /// </summary>
    void Loop::InitializeDebug()
    {
        System::Debug::DebugPrimitive::Init();
        System::Debug::DebugLogger::StartCommandLineListener();
    }

    /// <summary>
    /// デバッグ機能の終了処理を行う内部関数
    /// </summary>
    void Loop::FinalizeDebug()
    {
        System::Debug::DebugLogger::ShutdownAndSaveLog();
        System::Debug::DebugPrimitive::Uninit();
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
        System::Render::RenderPipeline::Begin();

        API::Scene().Draw();

        System::UI::ImGuiLayer::Render();

        System::Render::RenderPipeline::End();
    }
}  // namespace Game
