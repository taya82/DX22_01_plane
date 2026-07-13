// インクルード=================================================
#include "SceneStack.h"

#include "BaseScene.h"

namespace Game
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
        void SceneStack::Push(std::unique_ptr<BaseScene> scene, SceneMode mode, bool isInitialized)
        {
            if (!scene)
            {
                return;
            }

            if (m_isUpdateCycleActive)
            {
                PendingOperation operation;
                operation.type        = PendingOperationType::Push;
                operation.scene       = std::move(scene);
                operation.mode        = mode;
                operation.initialized = isInitialized;
                m_pendingOperations.emplace_back(std::move(operation));
                return;
            }

            PushImmediate(std::move(scene), mode, isInitialized);
        }

        /// <summary>
        /// 一番上のシーンを取り除く
        /// </summary>
        void SceneStack::Pop()
        {
            if (m_isUpdateCycleActive)
            {
                PendingOperation operation;
                operation.type = PendingOperationType::Pop;
                m_pendingOperations.emplace_back(std::move(operation));
                return;
            }

            PopImmediate();
        }

        /// <summary>
        /// 全てのシーンを破棄する
        /// </summary>
        void SceneStack::Clear()
        {
            if (m_isUpdateCycleActive)
            {
                PendingOperation operation;
                operation.type = PendingOperationType::Clear;
                m_pendingOperations.emplace_back(std::move(operation));
                return;
            }

            ClearImmediate();
        }

        /// <summary>
        /// 更新サイクルの開始
        /// </summary>
        void SceneStack::BeginUpdateCycle()
        {
            m_isUpdateCycleActive = true;
        }

        /// <summary>
        /// 更新サイクルの終了
        /// </summary>
        void SceneStack::EndUpdateCycle()
        {
            if (!m_isUpdateCycleActive)
            {
                return;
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

            m_isUpdateCycleActive = false;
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
        /// 固定ステップで発生した結果を反映
        /// </summary>
        void SceneStack::EndFixedStep()
        {
            const size_t begin = UpdateBeginIndex();
            for (size_t i = begin; i < m_stack.size(); ++i)
            {
                if (m_stack[i].scene)
                {
                    m_stack[i].scene->EndFixedStep();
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
        /// シーンの状態を更新する
        /// </summary>
        void SceneStack::Refresh()
        {
            const size_t begin = UpdateBeginIndex();
            for (size_t i = begin; i < m_stack.size(); ++i)
            {
                if (m_stack[i].scene)
                {
                    m_stack[i].scene->Refresh();
                }
            }
        }

        /// <summary>
        /// 全てのシーンを描画する
        /// </summary>
        void SceneStack::DrawAll()
        {
            for (const auto& entry : m_stack)
            {
                if (entry.scene)
                {
                    entry.scene->Draw();
                }
            }
        }

        /// <summary>
        /// 指定された名前のシーンを検索する
        /// </summary>
        /// <param name="sceneName">検索するシーンの5名前</param>
        /// <returns>見つかったシーンのポインタ、見つからなければ nullptr</returns>
        my::observer_ptr<BaseScene> SceneStack::FindScene(std::string_view sceneName)
        {
            for (auto it = m_stack.rbegin(); it != m_stack.rend(); ++it)
            {
                if (it->scene && std::string_view(it->scene->name()) == sceneName)
                {
                    return my::observer_ptr(it->scene);
                }
            }

            return nullptr;
        }

        /// <summary>
        /// シーンを即座にスタックに追加する内部関数
        /// </summary>
        /// <param name="scene">追加するシーン</param>
        /// <param name="mode">シーンの追加モード</param>
        /// <param name="isInitialized">シーンが既に初期化されているかどうか</param>
        void SceneStack::PushImmediate(std::unique_ptr<BaseScene> scene, SceneMode mode, bool isInitialized)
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
                }
            }

            m_stack.clear();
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
}  // namespace Game
