//インクルード=================================================
#include "Game.h"

#include "engine/System/Debug/DebugLogger.h"
#include "engine/System/Debug/DebugPrimitive.h"
#include "engine/common/FixedStep.h"
#include "engine/common/SingletonLocator.h"
#include "engine/game/scene/SceneTypes.h"
#include "engine/system/window/Window.h"
#include "engine/system/render/Device.h"
#include "engine/system/render/Pipeline.h"
#include "engine/system/scene/Renderer.h"
#include "engine/system/ui/Renderer.h"

// API
#include "engine/api/AudioManagerAPI.h"
#include "engine/api/InputManagerAPI.h"
#include "engine/api/SceneManagerAPI.h"
#include "engine/api/TimerAPI.h"

namespace Game
{
    namespace
    {
        static inline constexpr int MAX_STEPS = 4;     // 120 Hzで従来と同じ約33 ms分まで固定更新する
        static inline float s_accumulator     = 0.0f;  // 固定更新のための累積時間

        /// <summary>
        /// DirectXの初期化を行う内部関数
        /// </summary>
        [[nodiscard]] bool InitializeSystems()
        {
            // DirectXの起動
            bool result = System::Render::BootDirectX();
            if (!result)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("Failed to initialize DirectX.");
                return false;
            }
            // パイプラインの初期化
            result = System::Render::InitializePipeline();
            if (!result)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("Failed to initialize render pipeline.");
                System::Render::ShutdownDirectX();
                return false;
            }

            System::UI::Initialize(System::Window::GetWindow(),
                                   System::Render::GetDevice(),
                                   System::Render::GetDeviceContext());

            return true;
        }

        /// <summary>
        /// DirectXの終了処理を行う内部関数
        /// </summary>
        void FinalizeSystems()
        {
            System::UI::Shutdown();
            System::Render::FinalizePipeline();
            System::Render::ShutdownDirectX();
        }

        /// <summary>
        /// デバッグ機能の初期化を行う内部関数
        /// </summary>
        void InitializeDebug()
        {
            System::Debug::DebugPrimitive::Init();
            System::Debug::DebugLogger::StartCommandLineListener();
        }

        /// <summary>
        /// デバッグ機能の終了処理を行う内部関数
        /// </summary>
        void FinalizeDebug()
        {
            System::Debug::DebugLogger::ShutdownAndSaveLog();
            System::Debug::DebugPrimitive::Uninit();
        }

        /// <summary>
        /// ゲームループの初期化を行う内部関数
        /// </summary>
        [[nodiscard]] bool Initialize()
        {
            bool result = InitializeSystems();
            if (!result)
            {
                return false;
            }

            Common::AwakeAllSingletons();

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
        void Finalize()
        {
            FinalizeDebug();

            Common::DisposeAllSingletons();

            FinalizeSystems();
        }

        /// <summary>
        /// ゲーム全体の更新を行う内部関数
        /// </summary>
        void Update()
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
        void Draw()
        {
            System::Render::Begin();

            System::Scene::Render();

            System::UI::Render();

            System::Render::End();
        }
    }  // namespace

    /// <summary>
    /// ゲームのメインループの実行
    /// </summary>
    void Execute()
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
}  // namespace Game
