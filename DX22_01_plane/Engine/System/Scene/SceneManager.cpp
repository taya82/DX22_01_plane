// インクルード=================================================
#include "SceneManager.h"

#include <chrono>
#include <thread>

#include "Renderer.h"
#include "Scene.h"
#include "SceneFactory.h"
#include "engine/System/Debug/Logger.h"

// API
#include "engine/api/PhysicsManagerAPI.h"
#include "engine/api/ThreadPoolAPI.h"

namespace System
{
    namespace Scene
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        SceneManager::SceneManager() :
            m_loadAction(LoadAction::Prepare),
            m_addMode(SceneMode::Additive),
            m_transitionSceneShown(false),
            m_disposed(false)
        {}

        /// <summary>
        /// デフォルトデストラクタ
        /// </summary>
        SceneManager::~SceneManager() = default;

        /// <summary>
        /// 全てのシーンを破棄する
        /// </summary>
        void SceneManager::OnDispose()
        {
            m_disposed = true;
            if (m_task.future.valid())
            {
                m_task.Wait();
                // 未反映の生成結果も、各システムが有効なうちに解放する。
                m_task.future = {};
            }

            if (m_activeLoad.pStatus && m_activeLoad.Get() != SceneLoadStatus::Queued && m_activeLoad.Get() != SceneLoadStatus::Applied)
            {
                *m_activeLoad.pStatus = SceneLoadStatus::Failed;
            }

            if (m_loadedScene)
            {
                m_loadedScene->Finalize();
                m_loadedScene->Close();
                m_loadedScene.reset();
            }

            m_activeLoad = {};
            m_sceneStack.Dispose();
            FinalizeRenderer();
        }

        /// <summary>
        /// シーンを追加する
        /// </summary>
        /// <param name="sceneName">追加するシーンの名前</param>
        /// <param name="mode">シーンの更新モード</param>
        void SceneManager::AddScene(std::string_view sceneName, SceneMode mode)
        {
            (void)BeginLoad(sceneName, LoadAction::Add, {}, mode);
        }

        /// <summary>
        /// 一番上のシーンを削除する
        /// </summary>
        void SceneManager::RemoveScene()
        {
            m_transitionSceneShown = false;
            m_sceneStack.Pop();
        }

        /// <summary>
        /// シーンを切り替える
        /// </summary>
        /// <param name="sceneName">切り替えるシーンの名前</param>
        /// <param name="transition">シーン遷移の設定</param>
        void SceneManager::LoadAndChangeScene(std::string_view sceneName, const SceneTransition& transition)
        {
            (void)BeginLoad(sceneName, LoadAction::Change, transition);
        }

        /// <summary>
        /// シーンの準備を開始し、初期化後は切り替えが要求されるまで保持する
        /// </summary>
        /// <returns>ロード状態を参照するハンドル。要求を受け付けられない場合はFailedを返す</returns>
        SceneLoadHandle SceneManager::LoadScene(std::string_view sceneName, const SceneTransition& transition)
        {
            return BeginLoad(sceneName, LoadAction::Prepare, transition);
        }

        /// <summary>
        /// ハンドルに対応する準備済みシーンへの切り替えを予約する
        /// </summary>
        /// <returns>今回の要求で切り替えを予約できた場合はtrue</returns>
        bool SceneManager::ChangeLoadedScene(const SceneLoadHandle& handle)
        {
            if (m_disposed || handle.pStatus != m_activeLoad.pStatus || handle.Get() != SceneLoadStatus::Ready)
            {
                return false;
            }

            if (m_loadAction == LoadAction::Prepare && m_transitionSceneShown)
            {
                m_sceneStack.ReplaceBelowTop(std::move(m_loadedScene));
            }
            else
            {
                m_sceneStack.Clear();
                m_sceneStack.Push(std::move(m_loadedScene), SceneMode::Additive, true);
            }

            *handle.pStatus = SceneLoadStatus::Queued;
            System::Debug::Logger::Log(System::Debug::Logger::LogColor::Green, "Scene change queued");

            return true;
        }

        /// <summary>
        /// シーンを更新する
        /// </summary>
        void SceneManager::Update(int fixedUpdateCount)
        {
            ProcessLoadCompletion();

            m_sceneStack.BeginUpdateCycle();

            const bool shouldStepPhysics = !m_sceneStack.HasSuspendedScenes();

            for (int i = 0; i < fixedUpdateCount; ++i)
            {
                m_sceneStack.FixedUpdate();

                if (shouldStepPhysics)
                {
                    API::Physics().Step();
                }
            }

            m_sceneStack.FrameUpdate();
            m_sceneStack.LateUpdate();

            m_sceneStack.EndUpdateCycle();
            if (m_activeLoad.Get() == SceneLoadStatus::Queued)
            {
                if (m_loadAction == LoadAction::Prepare && m_transitionSceneShown)
                {
                    // スタックへの反映後、ロードシーンにフェードイン開始を知らせる。
                    *m_activeLoad.pStatus = SceneLoadStatus::Applied;
                }
                else
                {
                    m_activeLoad = {};
                }
            }
            else if (m_activeLoad.Get() == SceneLoadStatus::Applied && !m_transitionSceneShown)
            {
                // ロード画面が外れたので、次のロード要求を受け付ける。
                m_activeLoad = {};
            }
        }

        /// <summary>
        /// シーンの寿命を保護しながら、スタック順に参照する
        /// </summary>
        /// <param name="visitor">各シーンに対して実行される関数オブジェクト</param>
        void SceneManager::ForEachScene(const std::function<void(const Scene&)>& visitor) const
        {
            m_sceneStack.ForEachScene(visitor);
        }

        /// <summary>
        /// シーンの準備を行う内部関数
        /// </summary>
        /// <remarks>
        /// 別スレッドで実行される
        /// </remarks>
        /// <param name="name">準備するシーンの名前</param>
        /// <returns>準備を完了したシーンのポインタ、失敗たら nullptr</returns>
        std::unique_ptr<Scene> SceneManager::SceneSetUp(std::string_view name)
        {
            auto scene = SceneFactory::Create(name);
            if (!scene)
            {
                System::Debug::Logger::Warn("Failed to create scene: " + std::string(name));
                return nullptr;
            }

            return scene;
        }

        /// <summary>
        /// シーンの準備を開始する内部関数
        /// </summary>
        /// <param name="sceneName">準備するシーンの名前</param>
        /// <param name="action">準備完了後の処理。Addはシーン追加、Prepareは切り替え待ち、Changeは自動切り替え</param>
        /// <param name="transition">ロード中に表示する遷移シーンの設定</param>
        /// <param name="addMode">actionがAddのときに使用するシーンの更新モード</param>
        /// <returns>ロード状態を確認するハンドル。要求を受け付けられなかった場合、Get()はFailedを返す</returns>
        /// <remarks>進行中のロード要求がある間は、新しい要求を受け付けない。</remarks>
        SceneLoadHandle SceneManager::BeginLoad(std::string_view sceneName, LoadAction action, const SceneTransition& transition, SceneMode addMode)
        {
            if (m_disposed || m_activeLoad.pStatus)
            {
                return {};
            }

            m_activeLoad.pStatus    = std::make_shared<SceneLoadStatus>(SceneLoadStatus::Loading);
            m_loadAction           = action;
            m_addMode              = addMode;
            m_transitionSceneShown = false;
            const auto handle      = m_activeLoad;

            try
            {
                m_transitionSceneShown = transition.HasTransitionScene() && ShowTransitionScene(transition.transitionScene);
                if (action == LoadAction::Prepare && transition.HasTransitionScene() && !m_transitionSceneShown)
                {
                    FailLoad();
                    return handle;
                }

                System::Debug::Logger::Log(System::Debug::Logger::LogColor::Green, "Start loading scene: " + std::string(sceneName));

                m_task = API::ThreadPool().Enqueue(
                    [this, name = std::string(sceneName), action]()
                    {
                        return SceneSetUp(name);
                    });
            }
            catch (const std::exception& e)
            {
                System::Debug::Logger::Warn(std::string("Scene load failed: ") + e.what());
                FailLoad();
            }

            return handle;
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
                System::Debug::Logger::Warn("Failed to create transition scene: " + std::string(transitionSceneName));
                return false;
            }

            // ロード画面の演出中も、その下のシーンを更新する。
            m_sceneStack.Push(std::move(scene), SceneMode::Additive);
            return true;
        }

        /// <summary>
        /// ロード完了時の処理を行う内部関数
        /// </summary>
        void SceneManager::ProcessLoadCompletion()
        {
            if (!m_task.future.valid() || !IsLoading() || m_task.WaitFor(std::chrono::seconds(0)) != std::future_status::ready)
            {
                return;
            }

            std::unique_ptr<Scene> scene;
            try
            {
                scene = m_task.Get();
                if (!scene)
                {
                    FailLoad();
                    return;
                }

                scene->Initialize();
            }
            catch (const std::exception& e)
            {
                System::Debug::Logger::Warn(std::string("Scene load failed: ") + e.what());

                if (scene)
                {
                    scene->Finalize();
                    scene->Close();
                }

                FailLoad();

                return;
            }

            if (m_loadAction == LoadAction::Add)
            {
                m_sceneStack.Push(std::move(scene), m_addMode, true);

                *m_activeLoad.pStatus = SceneLoadStatus::Queued;
                System::Debug::Logger::Log(System::Debug::Logger::LogColor::Green, "Scene addition queued");

                return;
            }

            m_loadedScene        = std::move(scene);
            *m_activeLoad.pStatus = SceneLoadStatus::Ready;

            if (m_loadAction == LoadAction::Change)
            {
                (void)ChangeLoadedScene(m_activeLoad);
            }
        }

        /// <summary>
        /// ロード失敗を要求元に伝え、表示していた遷移シーンを閉じる
        /// </summary>
        void SceneManager::FailLoad()
        {
            *m_activeLoad.pStatus = SceneLoadStatus::Failed;
            m_activeLoad         = {};

            if (m_transitionSceneShown)
            {
                RemoveScene();
            }
        }
    }  // namespace Scene
}  // namespace System
