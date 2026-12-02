// インクルード=================================================
#include "SceneStack.h"

#include <exception>
#include <string>
#include <utility>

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
        /// デフォルトデストラクタ
        /// </summary>
        SceneStack::~SceneStack() = default;

        /// <summary>
        /// スタックにシーンを追加する
        /// </summary>
        /// <param name="scene">追加する未初期化のシーン</param>
        /// <param name="mode">シーンの追加モード</param>
        /// <param name="handle">追加を要求したロードハンドル。初期化に失敗した場合にFailedを設定する</param>
        void SceneStack::Push(std::unique_ptr<Scene> scene, SceneMode mode, SceneLoadHandle handle)
        {
            QueueScene(PendingOperationType::Push, std::move(scene), mode, std::move(handle));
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
        /// 操作を反映する時点で最上段が指定したロード要求のシーンなら削除する
        /// </summary>
        /// <param name="handle">削除対象を追加したロード要求のハンドル</param>
        void SceneStack::PopIfOwnedBy(const SceneLoadHandle& handle)
        {
            if (m_phase == Phase::Disposed || !handle.pStatus)
            {
                return;
            }

            PendingOperation operation;
            operation.type   = PendingOperationType::Pop;
            operation.handle = handle;
            m_pendingOperations.emplace_back(std::move(operation));
        }

        /// <summary>
        /// スタック内の全シーンを新しいシーンに置き換える操作を予約する
        /// </summary>
        /// <param name="scene">置き換え先となる未初期化のシーン</param>
        /// <param name="handle">切り替えを要求したロードハンドル</param>
        void SceneStack::ReplaceAll(std::unique_ptr<Scene> scene, SceneLoadHandle handle)
        {
            QueueScene(PendingOperationType::ReplaceAll, std::move(scene), SceneMode::Additive, std::move(handle));
        }

        /// <summary>
        /// 最上段のシーンを保持し、その下の全シーンを置き換える操作を予約する。
        /// </summary>
        /// <param name="scene">置き換え先となる未初期化のシーン</param>
        /// <param name="handle">切り替えを要求したロードハンドル</param>
        void SceneStack::ReplaceBelowTop(std::unique_ptr<Scene> scene, SceneLoadHandle handle)
        {
            QueueScene(PendingOperationType::ReplaceBelowTop, std::move(scene), SceneMode::Additive, std::move(handle));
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
                DiscardPending(operation);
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
                auto operation = std::move(m_pendingOperations.front());
                m_pendingOperations.pop_front();
                ApplyOperation(operation);
            }

            m_phase = Phase::Idle;
        }

        /// <summary>
        /// 固定更新を行う
        /// </summary>
        void SceneStack::FixedUpdate()
        {
            const std::size_t begin = UpdateBeginIndex();
            for (std::size_t i = begin; i < m_stack.size(); ++i)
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
            const std::size_t begin = UpdateBeginIndex();
            for (std::size_t i = begin; i < m_stack.size(); ++i)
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
            const std::size_t begin = UpdateBeginIndex();
            for (std::size_t i = begin; i < m_stack.size(); ++i)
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
        /// 更新サイクルの終了時に実行するシーンの追加または置き換えを予約する。
        /// </summary>
        /// <param name="type">予約する操作の種類</param>
        /// <param name="scene">スタックに配置する未初期化のシーン</param>
        /// <param name="mode">シーンを追加するときの更新モード</param>
        /// <param name="handle">操作を要求したロードハンドル</param>
        void SceneStack::QueueScene(PendingOperationType type, std::unique_ptr<Scene> scene, SceneMode mode, SceneLoadHandle handle)
        {
            if (!scene)
            {
                if (handle.pStatus)
                {
                    *handle.pStatus = SceneLoadStatus::Failed;
                }
                return;
            }

            PendingOperation operation;
            operation.type   = type;
            operation.scene  = std::move(scene);
            operation.mode   = mode;
            operation.handle = std::move(handle);

            if (m_phase == Phase::Disposed)
            {
                DiscardPending(operation);
                return;
            }

            m_pendingOperations.emplace_back(std::move(operation));
        }

        /// <summary>
        /// 保留中の操作をスタックに反映する内部関数
        /// </summary>
        /// <param name="operation">反映する操作</param>
        void SceneStack::ApplyOperation(PendingOperation& operation)
        {
            // 同じ要求に属するロード画面が先に失敗した場合などは、
            // 旧シーンを終了する前に、後続の追加・置き換え操作を取り消す。
            if (operation.scene && operation.handle.pStatus && operation.handle.Get() == SceneLoadStatus::Failed)
            {
                DiscardPending(operation);
                return;
            }

            switch (operation.type)
            {
                case PendingOperationType::Push:
                    PushImmediate(std::move(operation.scene), operation.mode, operation.handle);
                    break;

                case PendingOperationType::Pop:
                    // 通常のPopは最上段を削除する。失敗時のPopは要求元も照合する。
                    if (!operation.handle.pStatus || (!m_stack.empty() && m_stack.back().owner.pStatus == operation.handle.pStatus))
                    {
                        PopImmediate();
                    }
                    break;

                case PendingOperationType::ReplaceAll:
                    ClearImmediate();
                    PushImmediate(std::move(operation.scene), SceneMode::Additive, operation.handle);
                    break;

                case PendingOperationType::ReplaceBelowTop:
                    ReplaceBelowTopImmediate(std::move(operation.scene), operation.handle);
                    break;

                case PendingOperationType::Clear:
                    ClearImmediate();
                    break;
            }
        }

        /// <summary>
        /// 追加待ちのシーンを破棄し、対応するロード要求に失敗を通知する内部関数
        /// </summary>
        /// <param name="operation">取り消す操作</param>
        void SceneStack::DiscardPending(PendingOperation& operation)
        {
            if (!operation.scene)
            {
                return;
            }

            // スタックへの追加前なので、初期化済みシーン用のFinalize()は呼ばない。
            operation.scene->Close();

            if (operation.handle.pStatus)
            {
                *operation.handle.pStatus = SceneLoadStatus::Failed;
            }
        }

        /// <summary>
        /// シーンを即座にスタックに追加し、その直後に初期化する内部関数
        /// </summary>
        /// <param name="scene">追加する未初期化のシーン</param>
        /// <param name="mode">シーンの追加モード</param>
        /// <param name="handle">初期化に失敗した場合に通知するロードハンドル</param>
        void SceneStack::PushImmediate(std::unique_ptr<Scene> scene, SceneMode mode, const SceneLoadHandle& handle)
        {
            SceneEntry entry;
            entry.scene = std::move(scene);
            entry.mode  = mode;
            entry.owner = handle;
            m_stack.emplace_back(std::move(entry));

            // 初期化中に予約された操作だけを、失敗時に取り消せるようにする。
            const auto pendingCount = m_pendingOperations.size();
            auto& addedScene        = *m_stack.back().scene;

            try
            {
                addedScene.Initialize();
                return;
            }
            catch (const std::exception& e)
            {
                Debug::Logger::Warn(std::string("Scene initialization failed: ") + e.what());
            }
            catch (...)
            {
                Debug::Logger::Warn("Scene initialization failed");
            }

            if (handle.pStatus)
            {
                *handle.pStatus = SceneLoadStatus::Failed;
            }

            // 初期化の途中で作成されたオブジェクトやActorも解放する。
            addedScene.Finalize();
            addedScene.Close();
            m_stack.pop_back();

            while (m_pendingOperations.size() > pendingCount)
            {
                auto operation = std::move(m_pendingOperations.back());
                m_pendingOperations.pop_back();
                DiscardPending(operation);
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
        /// 最上段のシーンを保持し、その下の全シーンを即座に置き換える。
        /// </summary>
        /// <param name="scene">Additiveモードで配置する未初期化のシーン</param>
        /// <param name="handle">切り替えを要求したロードハンドル</param>
        void SceneStack::ReplaceBelowTopImmediate(std::unique_ptr<Scene> scene, const SceneLoadHandle& handle)
        {
            SceneEntry top;
            if (!m_stack.empty())
            {
                top = std::move(m_stack.back());
                m_stack.pop_back();
            }

            // 旧シーンを終了し、車や地面のActorが外れてから新シーンを初期化する。
            ClearImmediate();
            PushImmediate(std::move(scene), SceneMode::Additive, handle);

            if (top.scene)
            {
                // 退避したロード画面は初期化済みなので、エントリをそのまま戻す。
                m_stack.emplace_back(std::move(top));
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
        /// <returns>該当するシーン。存在しない場合はnullptr</returns>
        my::observer_ptr<Scene> SceneStack::FindSceneByType(std::string_view sceneName, const my::type_info& typeInfo) const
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
        std::size_t SceneStack::UpdateBeginIndex() const
        {
            if (m_stack.empty())
            {
                return m_stack.size();
            }

            std::size_t begin = m_stack.size() - 1;
            while (begin > 0 && m_stack[begin].mode == SceneMode::Additive)
            {
                --begin;
            }

            return begin;
        }
    }  // namespace Scene
}  // namespace System