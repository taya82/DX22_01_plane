// インクルード=================================================
#include "SceneManager.h"
#include "Engine/System/Debug/Profiler.h"

#include <chrono>
#include <exception>
#include <future>
#include <string>
#include <utility>

#include "Engine/System/Debug/Logger.h"
#include "Renderer.h"
#include "Scene.h"
#include "SceneFactory.h"

// API
#include "Engine/API/PhysicsManagerAPI.h"
#include "Engine/API/ThreadPoolAPI.h"

namespace System
{
    namespace Scene
    {
        namespace
        {
            /// <summary>
            /// シーンの準備を行う
            /// </summary>
            /// <remarks>
            /// 別スレッドで実行される
            /// </remarks>
            /// <param name="name">準備するシーンの名前</param>
            /// <returns>生成したシーンのポインタ。失敗した場合はnullptr</returns>
            [[nodiscard]] std::unique_ptr<Scene> SceneSetUp(std::string_view name)
            {
                auto scene = SceneFactory::Create(name);
                if (!scene)
                {
                    Debug::Logger::Warn("Failed to create scene: " + std::string(name));
                    return nullptr;
                }

                // シーンの非同期対応の読み込み処理を行う
                if (!scene->LoadAsync())
                {
                    return nullptr;
                }

                return scene;
            }
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        SceneManager::SceneManager() :
            m_disposed(false),
            m_asyncLoadCleanup(nullptr),
            m_loadAction(LoadAction::Prepare),
            m_addMode(SceneMode::Additive),
            m_hasTransitionScene(false)
        {}

        /// <summary>
        /// デフォルトデストラクタ
        /// </summary>
        SceneManager::~SceneManager() = default;

        /// <summary>
        /// 非同期読み込みの後処理を設定する
        /// </summary>
        /// <param name="cleanup">設定する後処理</param>
        void SceneManager::OnAwake(AsyncLoadCleanup cleanup)
        {
            m_asyncLoadCleanup = cleanup;
        }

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
                try
                {
                    if (auto scene = m_task.Get())
                    {
                        // ワーカーで生成しただけなので、Finalize()は呼ばない。
                        scene->Close();
                    }
                }
                catch (const std::exception& e)
                {
                    Debug::Logger::Warn(std::string("Scene creation failed: ") + e.what());
                }
                catch (...)
                {
                    Debug::Logger::Warn("Scene creation failed");
                }
            }

            if (m_activeLoad.pStatus && m_activeLoad.Get() != SceneLoadStatus::Applied)
            {
                *m_activeLoad.pStatus = SceneLoadStatus::Failed;
            }

            if (m_loadedScene)
            {
                // Readyで保持しているシーンも、スタックへの追加前なので未初期化。
                m_loadedScene->Close();
                m_loadedScene.reset();
            }

            m_activeLoad         = {};
            m_hasTransitionScene = false;

            m_sceneStack.Dispose();
            m_asyncLoadGuard.reset();
            FinalizeRenderer();
        }

        /// <summary>
        /// シーンを追加する
        /// </summary>
        /// <param name="sceneName">追加するシーンの名前</param>
        /// <param name="mode">シーンの更新モード</param>
        void SceneManager::AddScene(std::string_view sceneName, SceneMode mode)
        {
            BeginLoad(sceneName, LoadAction::Add, {}, mode);
        }

        /// <summary>
        /// 一番上のシーンを削除する
        /// </summary>
        void SceneManager::RemoveScene()
        {
            if (m_hasTransitionScene && (CancelLoad(m_activeLoad) || m_activeLoad.Get() == SceneLoadStatus::Failed))
            {
                // Update が要求に属するロード画面だけを閉じる。
                return;
            }

            m_hasTransitionScene = false;
            m_sceneStack.Pop();
        }

        /// <summary>
        /// シーンを切り替える
        /// </summary>
        /// <param name="sceneName">切り替えるシーンの名前</param>
        /// <param name="transition">シーン遷移の設定</param>
        void SceneManager::LoadAndChangeScene(std::string_view sceneName, const SceneTransition& transition)
        {
            BeginLoad(sceneName, LoadAction::Change, transition);
        }

        /// <summary>
        /// シーンの準備を開始し、生成後は切り替えが要求されるまで未初期化で保持する
        /// </summary>
        /// <param name="sceneName">準備するシーンの名前</param>
        /// <param name="transition">ロード中に表示する遷移シーンの設定</param>
        /// <returns>ロード状態を参照するハンドル。要求を受け付けられない場合はFailedを返す</returns>
        SceneLoadHandle SceneManager::LoadScene(std::string_view sceneName, const SceneTransition& transition)
        {
            return BeginLoad(sceneName, LoadAction::Prepare, transition);
        }

        /// <summary>
        /// ハンドルに対応する準備済みシーンへの切り替えを予約する
        /// </summary>
        /// <param name="handle">切り替えるシーンのロードハンドル</param>
        /// <returns>今回の要求で切り替えを予約できた場合はtrue</returns>
        bool SceneManager::ChangeLoadedScene(const SceneLoadHandle& handle)
        {
            if (m_disposed || !m_loadedScene || handle.pStatus != m_activeLoad.pStatus || handle.Get() != SceneLoadStatus::Ready)
            {
                return false;
            }

            if (m_loadAction == LoadAction::Prepare && m_hasTransitionScene)
            {
                // ロード画面を最前面に残し、その下のシーンだけを入れ替える。
                m_sceneStack.ReplaceBelowTop(std::move(m_loadedScene), handle);
            }
            else
            {
                // 旧シーンの終了と新シーンの追加を一つの操作として予約する。
                m_sceneStack.ReplaceAll(std::move(m_loadedScene), handle);
            }

            *handle.pStatus = SceneLoadStatus::Queued;
            Debug::Logger::Log(Debug::Logger::LogColor::Green, "Scene change queued");
            return true;
        }

        /// <summary>
        /// ロードをキャンセルする
        /// </summary>
        /// <param name="handle">キャンセルするロードのハンドル</param>
        /// <returns>キャンセルに成功したかどうか</returns>
        bool SceneManager::CancelLoad(const SceneLoadHandle& handle)
        {
            if (!handle.pStatus || handle.pStatus != m_activeLoad.pStatus)
            {
                return false;
            }
            const auto status = handle.Get();
            if (status != SceneLoadStatus::Loading && status != SceneLoadStatus::Ready)
            {
                return false;
            }

            FailLoad();
            return true;
        }

        /// <summary>
        /// シーンを更新する
        /// </summary>
        /// <param name="fixedUpdateCount">このフレームで行う固定更新の回数</param>
        void SceneManager::Update(int fixedUpdateCount)
        {
            ProcessLoadCompletion();

            m_sceneStack.BeginUpdateCycle();

            const bool shouldStepPhysics = !m_sceneStack.HasSuspendedScenes();

            for (int i = 0; i < fixedUpdateCount; ++i)
            {
                {
                    PROFILE_CPU(FixedUpdate);
                    PROFILE_COUNT(fixedSteps++);
                    m_sceneStack.FixedUpdate();
                }

                if (shouldStepPhysics)
                {
                    PROFILE_CPU(Physics);
                    PROFILE_COUNT(physicsSteps++);
                    API::Physics().Step();
                }
            }

            m_sceneStack.Update();
            m_sceneStack.LateUpdate();

            // 予約された操作を反映する。新しいシーンの初期化もここで完了する。
            m_sceneStack.EndUpdateCycle();

            UpdateLoadStatus();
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
            if (m_disposed || !m_asyncLoadCleanup || m_activeLoad.pStatus || m_task.future.valid())
            {
                return {};
            }

            m_activeLoad.pStatus = std::make_shared<SceneLoadStatus>(SceneLoadStatus::Loading);
            m_loadAction         = action;
            m_addMode            = addMode;
            m_hasTransitionScene = false;
            const auto handle    = m_activeLoad;

            try
            {
                if (transition.HasTransitionScene())
                {
                    m_hasTransitionScene = QueueTransitionScene(transition.transitionScene);

                    if (action == LoadAction::Prepare && !m_hasTransitionScene)
                    {
                        FailLoad();
                        return handle;
                    }
                }

                Debug::Logger::Log(Debug::Logger::LogColor::Green, "Start loading scene: " + std::string(sceneName));

                m_asyncLoadGuard.emplace(m_asyncLoadCleanup);
                m_task = API::ThreadPool().Enqueue(
                    [name = std::string(sceneName)]()
                    {
                        return SceneSetUp(name);
                    });
            }
            catch (const std::exception& e)
            {
                Debug::Logger::Warn(std::string("Scene load failed: ") + e.what());
                FailLoad();
            }
            catch (...)
            {
                Debug::Logger::Warn("Scene load failed");
                FailLoad();
            }

            return handle;
        }

        /// <summary>
        /// スタック操作の反映後にロード状態を更新する内部関数
        /// </summary>
        void SceneManager::UpdateLoadStatus()
        {
            if (!m_activeLoad.pStatus)
            {
                return;
            }

            if (m_activeLoad.Get() == SceneLoadStatus::Failed)
            {
                if (m_loadedScene)
                {
                    m_loadedScene->Close();
                    m_loadedScene.reset();
                }

                if (m_hasTransitionScene)
                {
                    // ロード画面の初期化自体が失敗した場合、
                    // その下に残ったタイトルシーンまで削除しないようにする。
                    m_sceneStack.PopIfOwnedBy(m_activeLoad);
                }

                m_hasTransitionScene = false;
                // 失敗やキャンセル後も、ワーカーの結果を回収してから後処理を行う。
                if (!m_task.future.valid())
                {
                    m_asyncLoadGuard.reset();
                    m_activeLoad = {};
                }
                return;
            }

            if (m_activeLoad.Get() == SceneLoadStatus::Queued)
            {
                // EndUpdateCycle で遷移先の初期化が完了した。
                m_asyncLoadGuard.reset();
                if (m_loadAction == LoadAction::Prepare && m_hasTransitionScene)
                {
                    // スタックへの反映後、ロードシーンにフェードイン開始を知らせる。
                    *m_activeLoad.pStatus = SceneLoadStatus::Applied;
                }
                else
                {
                    m_hasTransitionScene = false;
                    m_activeLoad         = {};
                }
            }
            else if (m_activeLoad.Get() == SceneLoadStatus::Applied && !m_hasTransitionScene)
            {
                // ロード画面が外れたので、次のロード要求を受け付ける。
                m_activeLoad = {};
            }
        }

        /// <summary>
        /// 遷移シーンをプッシュする内部関数
        /// </summary>
        /// <param name="transitionSceneName">遷移シーンの名前</param>
        /// <returns>遷移シーンのプッシュを予約できた場合はtrue、それ以外はfalse</returns>
        bool SceneManager::QueueTransitionScene(std::string_view transitionSceneName)
        {
            auto scene = SceneFactory::Create(transitionSceneName);
            if (!scene)
            {
                Debug::Logger::Warn("Failed to create transition scene: " + std::string(transitionSceneName));
                return false;
            }

            // ロード画面の演出中も、その下のシーンを更新する。
            m_sceneStack.Push(std::move(scene), SceneMode::Additive, m_activeLoad);
            return true;
        }

        /// <summary>
        /// ロード完了時の処理を行う内部関数
        /// </summary>
        /// <remarks>
        /// 生成結果を受け取り、追加または切り替えを予約する。
        /// Initialize()は、予約が反映されてシーンがスタックに入った直後に呼ばれる。
        /// </remarks>
        void SceneManager::ProcessLoadCompletion()
        {
            if (!m_task.future.valid() || m_task.WaitFor(std::chrono::seconds(0)) != std::future_status::ready)
            {
                return;
            }

            std::unique_ptr<Scene> scene;

            try
            {
                scene = m_task.Get();
            }
            catch (const std::exception& e)
            {
                Debug::Logger::Warn(std::string("Scene creation failed: ") + e.what());
                FailLoad();
                return;
            }
            catch (...)
            {
                Debug::Logger::Warn("Scene creation failed");
                FailLoad();
                return;
            }

            // シーンの生成中に遷移シーンが失敗した場合も、ワーカーの結果は回収する。
            if (!IsLoading())
            {
                if (scene)
                {
                    scene->Close();
                }
                return;
            }

            if (!scene)
            {
                FailLoad();
                return;
            }

            if (m_loadAction == LoadAction::Add)
            {
                m_sceneStack.Push(std::move(scene), m_addMode, m_activeLoad);

                *m_activeLoad.pStatus = SceneLoadStatus::Queued;
                Debug::Logger::Log(Debug::Logger::LogColor::Green, "Scene addition queued");
                return;
            }

            // 切り替え前に新シーンのRigidbodyが有効にならないよう、未初期化で保持する。
            m_loadedScene         = std::move(scene);
            *m_activeLoad.pStatus = SceneLoadStatus::Ready;

            if (m_loadAction == LoadAction::Change)
            {
                (void)ChangeLoadedScene(m_activeLoad);
            }
        }

        /// <summary>
        /// ロード失敗を要求元に伝える。表示していた遷移シーンはUpdate()で閉じる
        /// </summary>
        void SceneManager::FailLoad()
        {
            if (m_activeLoad.pStatus)
            {
                *m_activeLoad.pStatus = SceneLoadStatus::Failed;
            }
        }
    }  // namespace Scene
}  // namespace System
