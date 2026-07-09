//インクルード=================================================
#include "SceneManager.h"

#include <chrono>
#include <thread>

#include "BaseScene.h"
#include "SceneFactory.h"
#include "debug/DebugLogger.h"

// API
#include "api/ThreadPoolAPI.h"
#include "api/TimerAPI.h"

namespace Game
{
    namespace Scene
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        SceneManager::SceneManager() :
            m_isLoading(false)
        {}

        /// <summary>
        /// デフォルトデストラクタ
        /// </summary>
        SceneManager::~SceneManager() = default;

        /// <summary>
        /// シーンスタックの生成
        /// </summary>
        void SceneManager::OnAwake()
        {
            // 最初のシーンを積む
            auto scene = SceneFactory::Create("TitleScene");
            if (scene)
            {
                AddScene(std::move(scene));
            }
        }

        /// <summary>
        /// シーンスタックの後片付け
        /// </summary>
        void SceneManager::OnDispose()
        {
            if (m_taskHandle.future.valid())
            {
                m_taskHandle.Wait();
            }

            m_sceneStack.Clear();
        }

        /// <summary>
        /// シーンを追加（上に積む）
        /// </summary>
        /// <param name="scene">追加するシーン</param>
        /// <param name="isInitialized">シーンが初期化済みかどうか</param>
        void SceneManager::AddScene(std::unique_ptr<BaseScene> scene, bool isInitialized)
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            if (scene)
            {
                m_sceneStack.Push(std::move(scene), isInitialized);
            }
        }

        /// <summary>
        /// シーンを削除（上を取り除く）
        /// </summary>
        void SceneManager::RemoveScene()
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            m_sceneStack.Pop();
        }

        /// <summary>
        /// シーンの切り替えを行う
        /// </summary>
        /// <param name="sceneName">切り替え先のシーン名</param>
        void SceneManager::ChangeScene(std::string_view sceneName)
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            if (m_isLoading)
            {
                return;
            }

            Debug::DebugLogger::Log(Debug::DebugLogger::LogColor::Green,
                                    "Start loading scene: " + std::string(sceneName));

            m_isLoading = true;
            PushLoadScene();

            m_taskHandle = API::ThreadPool().Enqueue(
                [name = std::string(sceneName)]() -> std::unique_ptr<BaseScene>
                {
                    std::this_thread::sleep_for(std::chrono::seconds(1));

                    auto scene = SceneFactory::Create(name);
                    if (!scene)
                    {
                        Debug::DebugLogger::Warn("Failed to create scene: " + name);
                    }

                    return scene;
                });
        }

        /// <summary>
        /// ロード完了のチェックと、スタックの一番上のシーンの更新を行う
        /// </summary>
        void SceneManager::Update()
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            // ロード完了チェック
            ProcessLoadCompletion();

            m_accumulator += API::Timer().deltaTime();

            // フレームが重くても最大2回に制限
            constexpr int MAX_STEPS = 2;
            int steps               = 0;

            // --- 固定更新 ---
            while (m_accumulator >= FIXED_DT && steps < MAX_STEPS)
            {
                m_sceneStack.FixedUpdateTop();
                m_accumulator -= FIXED_DT;
                ++steps;
            }

            // --- 通常更新 ---
            m_sceneStack.UpdateTop();

            // --- 後更新 ---
            m_sceneStack.LateUpdateTop();
        }

        /// <summary>
        /// スタックにある全てのシーンを描画する
        /// </summary>
        void SceneManager::Draw()
        {
            std::lock_guard<std::recursive_mutex> lock(m_mtx);

            m_sceneStack.DrawAll();
        }

        /// <summary>
        /// ロード完了時の処理を行う内部関数
        /// </summary>
        void SceneManager::ProcessLoadCompletion()
        {
            if (!m_isLoading)
            {
                return;
            }

            // ロードが終わっているか確認
            bool isReady = m_taskHandle.future.valid()
                           && (m_taskHandle.WaitFor(std::chrono::seconds(0)) == std::future_status::ready);

            if (!isReady)
            {
                return;
            }

            m_isLoading = false;

            std::unique_ptr<BaseScene> newScene;
            try
            {
                newScene = m_taskHandle.Get();
            }
            catch (const std::exception& e)
            {
                Debug::DebugLogger::Warn(std::string("Scene load failed: ") + e.what());
                RemoveScene();
                return;
            }

            if (!newScene)
            {
                RemoveScene();  // ロードシーンを取り出す
                return;
            }

            m_sceneStack.Clear();
            AddScene(std::move(newScene));

            Debug::DebugLogger::Log(Debug::DebugLogger::LogColor::Green, "Scene loaded successfully");
        }

        /// <summary>
        /// ロードシーンをスタックに積む内部関数
        /// </summary>
        void SceneManager::PushLoadScene()
        {
            auto scene = SceneFactory::Create("LoadScene");
            if (scene)
            {
                AddScene(std::move(scene));
            }
        }
    }  // namespace Scene
}  // namespace Game