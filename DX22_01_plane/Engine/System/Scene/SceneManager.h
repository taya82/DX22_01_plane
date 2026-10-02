#pragma once

#include <functional>
#include <memory>
#include <mutex>
#include <my/observer_ptr.h>
#include <string_view>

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

            void ChangeScene(std::string_view sceneName, const SceneTransition& transition = {});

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
                std::lock_guard<std::recursive_mutex> lock(m_mtx);
                return m_isLoading;
            }

        private:
            using SceneTask = System::Thread::TaskHandle<std::unique_ptr<Scene>>;

        private:
            SceneStack m_sceneStack;

            // 非同期読み込み用変数
            bool m_isLoading;
            SceneTask m_task;
            std::function<void(std::unique_ptr<Scene>)> m_onLoadComplete;  // タスク完了時の動作を差し替え

            mutable std::recursive_mutex m_mtx;

        private:
            SceneManager();
            ~SceneManager();

            [[nodiscard]] auto SceneSetUp(std::string_view name) -> std::unique_ptr<Scene>;
            [[nodiscard]] bool ShowTransitionScene(std::string_view transitionSceneName);

            void ProcessLoadCompletion();
        };
    }  // namespace Scene
}  // namespace System