// インクルード=================================================
#include "SceneManager.h"

#include <chrono>
#include <thread>

#include "BaseScene.h"
#include "SceneFactory.h"
#include "SceneTypes.h"
#include "engine/System/Debug/DebugLogger.h"

// API
#include "engine/api/PhysicsManagerAPI.h"
#include "engine/api/ThreadPoolAPI.h"

namespace Game
{
    namespace Scene
    {
        /// <summary>
        /// メンバ変化の初期化
        /// </summary>
        SceneManager::SceneManager() :
            m_isLoading(false)
        {}

        /// <summary>
        /// デフォルトデストラクタ
        /// </summary>
        SceneManager::~SceneManager() = default;

        /// <summary>
        /// 最初のシーンを作成する
        /// </summary>
        void SceneManager::OnAwake()
        {
            AddScene(TITLE_SCENE);
        }

        /// <summary>
        /// 全てのシーンを破棄する
        /// </summary>
        void SceneManager::OnDispose()
        {
            if (m_task.future.valid())
            {
                m_task.Wait();
            }

            m_sceneStack.Clear();
        }

        /// <summary>
        /// シーンを追加する
        /// </summary>
        /// <param name="sceneName">追加するシーンの名前</param>
        /// <param name="mode">シーンの更新モード</param>
        void SceneManager::AddScene(std::string_view sceneName, SceneMode mode)
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            if (m_isLoading)
            {
                return;
            }

            System::Debug::DebugLogger::Log(System::Debug::DebugLogger::LogColor::Green,
                                            "Start loading and adding scene: " + std::string(sceneName));

            m_isLoading = true;

            // ロード完了後の処理
            m_onLoadComplete = [this, mode](std::unique_ptr<BaseScene> scene)
            {
                if (!scene)
                {
                    return;
                }
                m_sceneStack.Push(std::move(scene), mode, true);
                System::Debug::DebugLogger::Log(System::Debug::DebugLogger::LogColor::Green,
                                                "Scene added successfully");
            };

            // シーンの準備を非同期で行う
            m_task = API::ThreadPool().Enqueue(
                [this, name = std::string(sceneName)]()
                {
                    return SceneSetUp(name);
                });
        }

        /// <summary>
        /// 一番上のシーンを削除する
        /// </summary>
        void SceneManager::RemoveScene()
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            m_sceneStack.Pop();
        }

        /// <summary>
        /// シーンを切り替える
        /// </summary>
        /// <param name="sceneName">切り替えるシーンの名前</param>
        /// <param name="transition">シーン遷移の設定</param>
        void SceneManager::ChangeScene(std::string_view sceneName, const SceneTransition& transition)
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            if (m_isLoading)
            {
                return;
            }

            System::Debug::DebugLogger::Log(System::Debug::DebugLogger::LogColor::Green,
                                            "Start loading and changing scene: " + std::string(sceneName));

            m_isLoading = true;
            const bool transitionSceneShown =
                transition.HasTransitionScene() && ShowTransitionScene(transition.transitionScene);

            // ロード完了後の処理
            m_onLoadComplete = [this, transitionSceneShown](std::unique_ptr<BaseScene> scene)
            {
                if (!scene)
                {
                    // シーンの生成に失敗した場合、遷移シーンがあれば削除する
                    if (transitionSceneShown)
                    {
                        RemoveScene();
                    }
                    return;
                }
                m_sceneStack.Clear();
                m_sceneStack.Push(std::move(scene), SceneMode::Additive, true);
                System::Debug::DebugLogger::Log(System::Debug::DebugLogger::LogColor::Green,
                                                "Scene Changed successfully");
            };

            // シーンの準備を非同期で行う
            m_task = API::ThreadPool().Enqueue(
                [this, name = std::string(sceneName)]()
                {
                    std::this_thread::sleep_for(std::chrono::seconds(1));

                    return SceneSetUp(name);
                });
        }

        /// <summary>
        /// シーンを更新する
        /// </summary>
        void SceneManager::Update(int fixedUpdateCount)
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            ProcessLoadCompletion();

            m_sceneStack.BeginUpdateCycle();
            const bool shouldStepPhysics = !m_sceneStack.HasSuspendedScenes();

            for (int i = 0; i < fixedUpdateCount; ++i)
            {
                m_sceneStack.FixedUpdate();

                if (shouldStepPhysics)
                {
                    API::Physics().Step();
                    m_sceneStack.EndFixedStep();
                }
            }

            m_sceneStack.FrameUpdate();
            m_sceneStack.LateUpdate();
            m_sceneStack.Refresh();

            m_sceneStack.EndUpdateCycle();
        }

        /// <summary>
        /// シーンを描画する
        /// </summary>
        void SceneManager::Draw()
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            m_sceneStack.DrawAll();
        }

        /// <summary>
        /// 指定された名前のシーンを検索する
        /// </summary>
        /// <param name="sceneName">検索するシーンの名前</param>
        /// <returns>見つかったシーンのポインタ、見つからなければ nullptr</returns>
        my::observer_ptr<BaseScene> SceneManager::FindScene(std::string_view sceneName)
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            return m_sceneStack.FindScene(sceneName);
        }

        /// <summary>
        /// シーンの準備を行う内部関数
        /// </summary>
        /// <remarks>
        /// 別スレッドで実行される
        /// </remarks>
        /// <param name="name">準備するシーンの名前</param>
        /// <returns>準備を完了したシーンのポインタ、失敗たら nullptr</returns>
        std::unique_ptr<BaseScene> SceneManager::SceneSetUp(std::string_view name)
        {
            auto scene = SceneFactory::Create(name);
            if (!scene)
            {
                System::Debug::DebugLogger::Warn("Failed to create scene: " + std::string(name));
                return nullptr;
            }

            return scene;
        }

        /// <summary>
        /// ロード完了時の処理を行う内部関数
        /// </summary>
        void SceneManager::ProcessLoadCompletion()
        {
            if (!m_task.future.valid() || !m_isLoading)
            {
                return;
            }

            // 非同期タスクが完了しているか確認
            const bool isReady = m_task.WaitFor(std::chrono::seconds(0)) == std::future_status::ready;
            if (!isReady)
            {
                return;
            }

            m_isLoading = false;

            std::unique_ptr<BaseScene> newScene;
            try
            {
                newScene = m_task.Get();
            }
            catch (const std::exception& e)
            {
                System::Debug::DebugLogger::Warn(std::string("Scene load failed: ") + e.what());

                if (m_onLoadComplete)
                {
                    m_onLoadComplete(nullptr);
                    m_onLoadComplete = nullptr;
                }

                return;
            }

            if (!newScene)
            {
                if (m_onLoadComplete)
                {
                    m_onLoadComplete(nullptr);
                    m_onLoadComplete = nullptr;
                }

                return;
            }

            newScene->Initialize();

            if (m_onLoadComplete)
            {
                m_onLoadComplete(std::move(newScene));
                m_onLoadComplete = nullptr;
            }
        }

        /// <summary>
        /// 遷移シーンをプッシュする内部関数
        /// </summary>
        /// <param name="transitionSceneName">遷移シーンの名前</param>
        /// <returns>遷移シーンのプッシュに成功した場合は true、それ以外は false</returns>
        bool SceneManager::ShowTransitionScene(std::string_view transitionSceneName)
        {
            auto scene = SceneFactory::Create(transitionSceneName);
            if (!scene)
            {
                System::Debug::DebugLogger::Warn("Failed to create transition scene: "
                                                 + std::string(transitionSceneName));
                return false;
            }

            m_sceneStack.Push(std::move(scene), SceneMode::Overlay);
            return true;
        }
    }  // namespace Scene
}  // namespace Game