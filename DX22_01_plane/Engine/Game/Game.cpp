//インクルード=================================================
#include "Game.h"

#include "Engine/Common/FixedStep.h"
#include "Engine/Common/SingletonLocator.h"
#include "Engine/Game/Scene/SceneTypes.h"
#include "Engine/System/Debug/Logger.h"
#include "Engine/System/Debug/Primitive.h"
#include "Engine/System/Debug/Profiler.h"
#include "Engine/System/Render/Device.h"
#include "Engine/System/Render/Pipeline.h"
#include "Engine/System/Scene/Renderer.h"
#include "Engine/System/UI/Renderer.h"
#include "Engine/System/Window/Window.h"

// API
#include "Engine/API/AudioManagerAPI.h"
#include "Engine/API/InputManagerAPI.h"
#include "Engine/API/SceneManagerAPI.h"
#include "Engine/API/TimerAPI.h"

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
                System::Debug::Logger::ErrorToMessageBox("Failed to initialize DirectX.");
                return false;
            }
            // パイプラインの初期化
            result = System::Render::InitializePipeline();
            if (!result)
            {
                System::Debug::Logger::ErrorToMessageBox("Failed to initialize render pipeline.");
                System::Render::ShutdownDirectX();
                return false;
            }

            System::UI::Initialize(System::Window::GetWindow(), System::Render::GetDevice(), System::Render::GetDeviceContext());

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
            System::Debug::Primitive::Init();
            System::Debug::Logger::StartCommandLineListener();

#if defined(ENABLE_PROFILER)
            System::Debug::Profiler::Initialize();
#endif
        }

        /// <summary>
        /// デバッグ機能の終了処理を行う内部関数
        /// </summary>
        void FinalizeDebug()
        {
#if defined(ENABLE_PROFILER)
            System::Debug::Profiler::Shutdown();
#endif

            System::Debug::Logger::ShutdownAndSaveLog();
            System::Debug::Primitive::Uninit();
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

            API::Scene().LoadScene(Game::Scene::TITLE_SCENE, {Game::Scene::LOAD_SCENE});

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
            PROFILE_CPU(Update);

            auto& input = API::Input();
            input.Update();

            // カーソルの表示とImGuiのマウス入力を同じ条件で切り替える
            const bool isMouseInput = input.GetLastInputDevice() == System::Input::InputDevice::Mouse;
            System::Window::SetCursorVisible(isMouseInput);
            System::UI::SetMouseInputEnabled(isMouseInput);

            API::Audio().Update(API::Timer().GetDeltaTime());

            {
                // 固定更新の回数を計算
                const int fixedUpdateCount =
                    Common::CalculateFixedUpdateCount(API::Timer().GetDeltaTime(), Utility::Timer::FIXED_DELTA_TIME, MAX_STEPS, s_accumulator);

                API::Scene().Update(fixedUpdateCount);
            }
        }

        /// <summary>
        /// ゲームの描画を行う内部関数
        /// </summary>
        void Draw()
        {
            {
                PROFILE_CPU(Render);
#if defined(ENABLE_PROFILER)
                System::Debug::Profiler::BeginScene();
#endif
                System::Render::Begin();
                System::Scene::Render();
#if defined(ENABLE_PROFILER)
                System::Debug::Profiler::EndScene();
#endif
            }
            {
                PROFILE_CPU(UI);
                System::UI::Render();
            }
            PROFILE_CPU(Present);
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

                // ゲーム画面から切り離したImGuiパネルの操作も入力デバイスの判定に含める
                if (msg.hwnd == System::Window::GetWindow() || System::UI::IsViewportWindow(msg.hwnd))
                {
                    API::Input().ProcessMessage(msg);
                }

                TranslateMessage(&msg);
                DispatchMessage(&msg);
                continue;
            }

            API::Timer().BeginFrame();

            Update();
            Draw();

            PROFILE_CPU(Wait);
            if (!API::Timer().IsFrameLimitEnabled())
            {
                System::Render::LimitFrameQueue();
            }
            API::Timer().EndFrame();
        }

        Finalize();
    }
}  // namespace Game
