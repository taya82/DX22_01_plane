#pragma once

#include <functional>
#include <memory>
#include <my/observer_ptr.h>
#include <string_view>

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
            void OnDispose();

            void Update(int fixedUpdateCount = 0);

            // スタック順に参照する。visitor実行中もシーンの寿命を保護する。
            void ForEachScene(const std::function<void(const Scene&)>& visitor) const;

            void AddScene(std::string_view sceneName, SceneMode mode = SceneMode::Additive);
            void RemoveScene();

            void LoadAndChangeScene(std::string_view sceneName, const SceneTransition& transition = {});
            [[nodiscard]] SceneLoadHandle LoadScene(std::string_view sceneName, const SceneTransition& transition = {});
            [[nodiscard]] bool ChangeLoadedScene(const SceneLoadHandle& handle);

            /// <summary>
            /// 指定された名前と型に一致するシーンを検索する
            /// </summary>
            /// <typeparam name="T">検索するシーンの型</typeparam>
            /// <param name="sceneName">検索するシーンの名前</param>
            /// <returns>該当するシーン。存在しなければnullptr</returns>
            template<typename T>
            requires std::is_base_of_v<Scene, T>
            [[nodiscard]] my::observer_ptr<T> FindScene(std::string_view sceneName) const
            {
                return m_sceneStack.Find<T>(sceneName);
            }

            /// <summary>
            /// シーンがロード中かどうかを取得する
            /// </summary>
            /// <returns>ロード中であれば true を返す</returns>
            [[nodiscard]] bool IsLoading() const
            {
                return m_activeLoad.Get() == SceneLoadStatus::Loading;
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] SceneLoadHandle GetTransitionLoadHandle() const
            {
                return m_transitionSceneShown && m_loadAction == LoadAction::Prepare ? m_activeLoad : SceneLoadHandle {};
            }

        private:
            using SceneTask = System::Thread::TaskHandle<std::unique_ptr<Scene>>;

            enum class LoadAction
            {
                Add,
                Prepare,
                Change
            };

        private:
            SceneStack m_sceneStack;

            // 非同期読み込み用変数
            SceneTask m_task;
            SceneLoadHandle m_activeLoad;
            std::unique_ptr<Scene> m_loadedScene;
            LoadAction m_loadAction;
            SceneMode m_addMode;
            bool m_transitionSceneShown;
            bool m_disposed;

        private:
            SceneManager();
            ~SceneManager();

            [[nodiscard]] auto SceneSetUp(std::string_view name) -> std::unique_ptr<Scene>;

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
