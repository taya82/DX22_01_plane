//インクルード=================================================
#include "Game.h"

#include "common/FixedStep.h"
#include "common/SingletonLocator.h"
#include "System/Debug/DebugLogger.h"
#include "System/Debug/DebugUI.h"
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
    namespace Core
    {
        /// <summary>
        /// ゲーム全体の初期化
        /// </summary>
        bool Game::InitializeSystems()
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
        /// ゲーム全体の終了処理
        /// </summary>
        void Game::FinalizeSystems()
        {
            FinalizeDebug();

            Common::DisposeAllSingletons();

            FinalizeDirectX();
        }

        /// <summary>
        /// ゲームのメインループ
        /// </summary>
        void Game::MainLoop()
        {
            API::Timer().BeginFrame();

            Update();
            Draw();

            API::Timer().EndFrame();
        }

        /// <summary>
        /// DirectXの初期化を行う内部関数
        /// </summary>
        bool Game::InitializeDirectX()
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
                return false;
            }

            return true;
        }

        /// <summary>
        /// DirectXの終了処理を行う内部関数
        /// </summary>
        void Game::FinalizeDirectX()
        {
            RenderPipeline::FinalizePipeline();
            RenderSystem::ShutdownDirectX();
        }

        /// <summary>
        /// デバッグ機能の初期化を行う内部関数
        /// </summary>
        void Game::InitializeDebug()
        {
            DebugLogger::StartCommandLineListener();
            DebugUI::InitializeImGui(Window::window(), RenderSystem::device(), RenderSystem::deviceContext());
        }

        /// <summary>
        /// デバッグ機能の終了処理を行う内部関数
        /// </summary>
        void Game::FinalizeDebug()
        {
            DebugUI::FinalizeImGui();
            DebugLogger::ShutdownAndSaveLog();
        }

        /// <summary>
        /// ゲーム全体の更新を行う内部関数
        /// </summary>
        void Game::Update()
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
        void Game::Draw()
        {
            RenderPipeline::Begin();

            API::Scene().Draw();

            DebugUI::Render();

            RenderPipeline::End();
        }
    }  // namespace Core
}  // namespace Game