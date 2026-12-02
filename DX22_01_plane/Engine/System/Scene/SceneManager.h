#pragma once

#include <functional>
#include <memory>
#include <my/observer_ptr.h>
#include <optional>
#include <string_view>
#include <type_traits>

#include "SceneLoadHandle.h"
#include "SceneStack.h"
#include "engine/common/Singleton.h"
#include "engine/system/Thread/TaskHandle.h"

namespace System
{
    namespace Scene
    {
        class Scene;

        /// <summary>
        /// シーン遷移の設定を表す構造体
        /// </summary>
        struct SceneTransition
        {
            static constexpr std::string_view NONE = "";
            std::string_view transitionScene       = NONE;

            [[nodiscard]] bool HasTransitionScene() const
            {
                return transitionScene != NONE;
            }
        };

        /// <summary>
        /// <para>シーンの管理を行うクラス</para>
        /// <para>非同期でシーンの生成を行い、シーンの切り替えやシーンの追加を管理する</para>
        /// </summary>
        class SceneManager : public Common::Singleton<SceneManager>
        {
            friend class Common::Singleton<SceneManager>;

        public:
            using AsyncLoadCleanup = void (*)();

            void OnAwake(AsyncLoadCleanup cleanup);
            void OnDispose();

            void Update(int fixedUpdateCount = 0);

            // スタック順に参照する。visitor実行中もシーンの寿命を保護する。
            void ForEachScene(const std::function<void(const Scene&)>& visitor) const;

            void AddScene(std::string_view sceneName, SceneMode mode = SceneMode::Additive);
            void RemoveScene();

            void LoadAndChangeScene(std::string_view sceneName, const SceneTransition& transition = {});
            [[nodiscard]] SceneLoadHandle LoadScene(std::string_view sceneName, const SceneTransition& transition = {});
            [[nodiscard]] bool ChangeLoadedScene(const SceneLoadHandle& handle);

            // 初期化の予約前に遷移を取り消す。進行中のタスクは回収してから次の要求を受け付ける。
            [[nodiscard]] bool CancelLoad(const SceneLoadHandle& handle);

            /// <summary>
            /// 指定された名前と型に一致するシーンを検索する
            /// </summary>
            /// <typeparam name="T">検索するシーンの型</typeparam>
            /// <param name="sceneName">検索するシーンの名前</param>
            /// <returns>該当するシーン。存在しない場合はnullptr</returns>
            template<typename T>
            requires std::is_base_of_v<Scene, T>
            [[nodiscard]] my::observer_ptr<T> FindScene(std::string_view sceneName) const
            {
                return m_sceneStack.Find<T>(sceneName);
            }

            /// <summary>
            /// シーンがロード中かどうかを取得する
            /// </summary>
            /// <returns>ロード中であればtrueを返す</returns>
            [[nodiscard]] bool IsLoading() const
            {
                return m_activeLoad.Get() == SceneLoadStatus::Loading;
            }

        public:
            // --- ゲッター ---

            /// <summary>
            /// 遷移シーンが切り替えとフェードを制御するためのハンドルを取得する
            /// </summary>
            [[nodiscard]] SceneLoadHandle GetTransitionLoadHandle() const
            {
                return m_transitionSceneShown && m_loadAction == LoadAction::Prepare ? m_activeLoad : SceneLoadHandle {};
            }

        private:
            using SceneTask = System::Thread::TaskHandle<std::unique_ptr<Scene>>;

        private:
            /// <summary>
            /// シーンの読み込みアクションを表す列挙型
            /// </summary>
            enum class LoadAction
            {
                Add,
                Prepare,
                Change
            };

            /// <summary>
            /// ロード要求が完了するか破棄されたときに、登録された後処理を一度だけ行う。
            /// </summary>
            struct AsyncLoadGuard
            {
                explicit AsyncLoadGuard(AsyncLoadCleanup cleanup) :
                    cleanup(cleanup)
                {}
                AsyncLoadGuard(const AsyncLoadGuard&)            = delete;
                AsyncLoadGuard& operator=(const AsyncLoadGuard&) = delete;
                ~AsyncLoadGuard()
                {
                    cleanup();
                }

                AsyncLoadCleanup cleanup;
            };

        private:
            // マネージャー全体の状態
            SceneStack m_sceneStack;                        // シーンと、フレーム末尾に反映するスタック操作を保持する。
            bool m_disposed;                                // 終了処理の開始後は新しいロード要求を受け付けない。
            AsyncLoadCleanup m_asyncLoadCleanup = nullptr;  // 起動時に登録し、各要求のガードに渡す後処理。

            // 現在のロード要求と遷移方法
            SceneLoadHandle m_activeLoad;  // 呼び出し元とロード状態を共有するハンドル。
            LoadAction m_loadAction;       // 追加・切り替え待ち・自動切り替えのいずれか。
            SceneMode m_addMode;           // Add のときにスタックへ渡す更新モード。
            bool m_transitionSceneShown;   // ロード画面の追加を予約してから取り外すまでの状態。

            // ロード開始から初期化または破棄まで、要求ごとに保持するもの
            std::optional<AsyncLoadGuard> m_asyncLoadGuard;  // 正常時は初期化後、中止・失敗時はタスク回収後に後処理を行う。
            SceneTask m_task;                                // ワーカーが生成したシーンをメインスレッドで受け取る。
            std::unique_ptr<Scene> m_loadedScene;            // Ready で待機する未初期化のシーン。切り替え予約時にスタックへ渡す。

        private:
            SceneManager();
            ~SceneManager();

            [[nodiscard]] static auto SceneSetUp(std::string_view name) -> std::unique_ptr<Scene>;

            [[nodiscard]] SceneLoadHandle BeginLoad(std::string_view sceneName,
                                                    LoadAction action,
                                                    const SceneTransition& transition,
                                                    SceneMode addMode = SceneMode::Additive);

            [[nodiscard]] bool ShowTransitionScene(std::string_view transitionSceneName);

            void ProcessLoadCompletion();
            void FailLoad();
        };
    }  // namespace Scene
}  // namespace System
