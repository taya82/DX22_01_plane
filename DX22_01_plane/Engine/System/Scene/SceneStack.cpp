// インクルード=================================================
#include "SceneStack.h"

#include "Scene.h"
#include "engine/system/debug/Logger.h"

namespace System
{
    namespace Scene
    {
        /// <summary>
        /// スタックの確保
        /// </summary>
        SceneStack::SceneStack()
        {
            m_stack.reserve(10);
        }

        /// <summary>
        /// スタックにシーンを追加する
        /// </summary>
        /// <param name="scene">追加するシーン</param>
        /// <param name="mode">シーンの追加モード</param>
        /// <param name="isInitialized">シーンが既に初期化されているかどうか</param>
        void SceneStack::Push(std::unique_ptr<Scene> scene, SceneMode mode, bool isInitialized)
        {
            if (!scene)
            {
                return;
            }

            if (m_phase == Phase::Disposed)
            {
                if (isInitialized)
                {
                    scene->Finalize();
                }
                scene->Close();
                return;
            }

            PendingOperation operation;
            operation.type        = PendingOperationType::Push;
            operation.scene       = std::move(scene);
            operation.mode        = mode;
            operation.initialized = isInitialized;
            m_pendingOperations.emplace_back(std::move(operation));
        }

        /// <summary>
        /// スタックからシーンを削除する
        /// </summary>
        void SceneStack::Pop()
        {
            if (m_phase == Phase::Disposed)
            {
                return;
            }
            PendingOperation operation;
            operation.type = PendingOperationType::Pop;
            m_pendingOperations.emplace_back(std::move(operation));
        }

        /// <summary>
        /// スタックをクリアする
        /// </summary>
        void SceneStack::Clear()
        {
            if (m_phase == Phase::Disposed)
            {
                return;
            }
            PendingOperation operation;
            operation.type = PendingOperationType::Clear;
            m_pendingOperations.emplace_back(std::move(operation));
        }

        /// <summary>
        /// スタックを即座に破棄する
        /// </summary>
        void SceneStack::Dispose()
        {
            if (m_phase == Phase::Disposed)
            {
                return;
            }
            if (m_phase != Phase::Idle)
            {
                Debug::Logger::Error("SceneStack::Dispose requires an idle stack");
                return;
            }

            // 終了コールバックからの操作も予約させない。
            m_phase = Phase::Disposed;
            while (!m_pendingOperations.empty())
            {
                auto operation = std::move(m_pendingOperations.front());
                m_pendingOperations.pop_front();
                if (operation.scene)
                {
                    if (operation.initialized)
                    {
                        operation.scene->Finalize();
                    }
                    operation.scene->Close();
                }
            }
            ClearImmediate();
        }

        /// <summary>
        /// 更新サイクルの開始
        /// </summary>
        void SceneStack::BeginUpdateCycle()
        {
            if (m_phase == Phase::Idle)
            {
                m_phase = Phase::Updating;
            }
        }

        /// <summary>
        /// 更新サイクルの終了
        /// </summary>
        void SceneStack::EndUpdateCycle()
        {
            if (m_phase != Phase::Updating)
            {
                return;
            }

            m_phase = Phase::Finishing;

            // 停止中のシーンも含め、更新走査が終わってから所有者に削除を依頼する。
            for (auto& entry : m_stack)
            {
                if (entry.scene)
                {
                    entry.scene->ProcessPendingDestroy();
                }
            }

            // 保留中の操作を順次実行
            while (!m_pendingOperations.empty())
            {
                PendingOperation operation = std::move(m_pendingOperations.front());
                m_pendingOperations.pop_front();

                switch (operation.type)
                {
                    case PendingOperationType::Push:
                        PushImmediate(std::move(operation.scene), operation.mode, operation.initialized);
                        break;

                    case PendingOperationType::Pop:
                        PopImmediate();
                        break;

                    case PendingOperationType::Clear:
                        ClearImmediate();
                        break;
                }
            }

            m_phase = Phase::Idle;
        }

        /// <summary>
        /// 固定更新を行う
        /// </summary>
        void SceneStack::FixedUpdate()
        {
            const size_t begin = UpdateBeginIndex();
            for (size_t i = begin; i < m_stack.size(); ++i)
            {
                if (m_stack[i].scene)
                {
                    m_stack[i].scene->FixedUpdate();
                }
            }
        }

        /// <summary>
        /// フレーム更新を行う
        /// </summary>
        void SceneStack::FrameUpdate()
        {
            const size_t begin = UpdateBeginIndex();
            for (size_t i = begin; i < m_stack.size(); ++i)
            {
                if (m_stack[i].scene)
                {
                    m_stack[i].scene->Update();
                }
            }
        }

        /// <summary>
        /// 後処理の更新を行う
        /// </summary>
        void SceneStack::LateUpdate()
        {
            const size_t begin = UpdateBeginIndex();
            for (size_t i = begin; i < m_stack.size(); ++i)
            {
                if (m_stack[i].scene)
                {
                    m_stack[i].scene->LateUpdate();
                }
            }
        }

        /// <summary>
        /// スタック順に全てのシーンを参照する（Overlayの下のシーンも含む）
        /// </summary>
        /// <param name="visitor">各シーンに対して実行される関数オブジェクト</param>
        void SceneStack::ForEachScene(const std::function<void(const Scene&)>& visitor) const
        {
            for (const auto& entry : m_stack)
            {
                if (entry.scene)
                {
                    visitor(*entry.scene);
                }
            }
        }

        /// <summary>
        /// シーンを即座にスタックに追加する内部関数
        /// </summary>
        /// <param name="scene">追加するシーン</param>
        /// <param name="mode">シーンの追加モード</param>
        /// <param name="isInitialized">シーンが既に初期化されているかどうか</param>
        void SceneStack::PushImmediate(std::unique_ptr<Scene> scene, SceneMode mode, bool isInitialized)
        {
            SceneEntry entry;
            entry.scene = std::move(scene);
            entry.mode  = mode;

            m_stack.emplace_back(std::move(entry));

            if (!isInitialized)
            {
                m_stack.back().scene->Initialize();
            }
        }

        /// <summary>
        /// シーンを即座にスタックから削除する内部関数
        /// </summary>
        void SceneStack::PopImmediate()
        {
            if (m_stack.empty())
            {
                return;
            }

            m_stack.back().scene->Finalize();
            m_stack.back().scene->Close();
            m_stack.pop_back();

            if (!m_stack.empty())
            {
                m_stack.back().scene->Resume();
            }
        }

        /// <summary>
        /// スタック内の全てのシーンを即座に削除する内部関数
        /// </summary>
        void SceneStack::ClearImmediate()
        {
            for (auto it = m_stack.rbegin(); it != m_stack.rend(); ++it)
            {
                if (it->scene)
                {
                    it->scene->Finalize();
                    it->scene->Close();
                }
            }

            m_stack.clear();
        }

        /// <summary>
        /// 指定された名前と型に一致するシーンを検索する内部関数
        /// </summary>
        /// <param name="sceneName">検索するシーンの名前</param>
        /// <param name="typeInfo">検索するシーンの型情報</param>
        /// <returns>該当するシーン。存在しなければnullptr</returns>
        my::observer_ptr<Scene> SceneStack::FindSceneByType(std::string_view sceneName,
                                                            const my::type_info& typeInfo) const
        {
            for (auto it = m_stack.rbegin(); it != m_stack.rend(); ++it)
            {
                if (!it->scene)
                {
                    continue;
                }

                if (std::string_view(it->scene->GetName()) != sceneName)
                {
                    continue;
                }

                if (!it->scene->GetTypeInfo().is_derived_from(typeInfo))
                {
                    continue;
                }

                return it->scene.get();
            }

            return nullptr;
        }

        /// <summary>
        /// 更新を開始するインデックスを取得する内部関数
        /// </summary>
        /// <returns>更新を開始するインデックス</returns>
        size_t SceneStack::UpdateBeginIndex() const
        {
            if (m_stack.empty())
            {
                return m_stack.size();
            }

            size_t begin = m_stack.size() - 1;
            while (begin > 0 && m_stack[begin].mode == SceneMode::Additive)
            {
                --begin;
            }

            return begin;
        }
    }  // namespace Scene
}  // namespace System
