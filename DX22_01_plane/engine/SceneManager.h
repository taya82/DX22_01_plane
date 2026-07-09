#pragma once

#include <memory>
#include <mutex>
#include <my/observer_ptr.h>

#include "SceneStack.h"
#include "common/Singleton.h"
#include "system/TaskHandle.h"

namespace Game
{
    namespace Scene
    {
        class BaseScene;

        /// <summary>
        /// <para>シーンの管理を行うクラス</para>
        /// <para>非同期でシーンの生成を行い、シーンの切り替えやシーンの追加を管理する</para>
        /// </summary>
        class SceneManager : public Common::Singleton<SceneManager>
        {
            friend class Common::Singleton<SceneManager>;

        private:
            SceneStack m_sceneStack;  // シーンスタック

            static constexpr float FIXED_DT = 1.0f / 60.0f;  // 60Hz固定
            float m_accumulator             = 0.0f;

            // --- 非同期読み込み用変数 ---
            bool m_isLoading;
            System::TaskHandle<std::unique_ptr<BaseScene>> m_taskHandle;

            mutable std::recursive_mutex m_mtx;

        private:
            SceneManager();
            ~SceneManager();

            // ロード完了時の処理
            void ProcessLoadCompletion();

            // ロードシーンをプッシュする
            void PushLoadScene();

        public:
            void OnAwake();
            void OnDispose();

            void Update();
            void Draw();

            void AddScene(std::unique_ptr<BaseScene> nextScene, bool isInitialized = false);  // 上に積む
            void RemoveScene();                                                               // 一番上を外す

            void ChangeScene(std::string_view sceneName);

            /// <summary>
            /// シーンがロード中かどうかを取得する
            /// </summary>
            /// <returns>ロード中であれば true を返す</returns>
            [[nodiscard]] bool IsLoading() const
            {
                std::lock_guard<std::recursive_mutex> lock(m_mtx);
                return m_isLoading;
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] auto currentScene(this auto& self)
            {
                std::lock_guard<std::recursive_mutex> lock(self.m_mtx);
                return my::observer_ptr(self.m_sceneStack.topScene());
            }
        };
    }  // namespace Scene
}  // namespace Game