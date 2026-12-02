#pragma once

#include <cstddef>
#include <deque>
#include <functional>
#include <memory>
#include <my/observer_ptr.h>
#include <my/type_info.h>
#include <string_view>
#include <type_traits>
#include <vector>

#include "SceneLoadHandle.h"
#include "engine/common/NonCopyable.h"

namespace System
{
    namespace Scene
    {
        class Scene;

        /// <summary>
        /// シーンの追加の仕方を表す列挙型
        /// </summary>
        enum class SceneMode
        {
            Additive,  // 追加したシーン + 既存のシーンを更新する
            Overlay,   // 追加したシーンより下のシーンの更新を停止する
        };

        /// <summary>
        /// <para>シーンをスタックで管理するクラス</para>
        /// <para>シーンの追加・削除・更新を行う</para>
        /// </summary>
        class SceneStack : private Common::NonCopyable
        {
        public:
            SceneStack();
            ~SceneStack();

            // 操作を予約し、EndUpdateCycleで順次実行する。
            // 追加するシーンは未初期化で受け取り、スタックに入れた直後に初期化する。
            void Push(std::unique_ptr<Scene> scene, SceneMode mode, SceneLoadHandle handle = {});
            void Pop();

            // 指定したロード要求のシーンが最上段にあるときだけ取り除く。
            void PopIfOwnedBy(const SceneLoadHandle& handle);

            // スタック全体を入れ替える。
            void ReplaceAll(std::unique_ptr<Scene> scene, SceneLoadHandle handle = {});

            // 最上段のシーンを保持し、その下を新しいシーンに入れ替える。
            void ReplaceBelowTop(std::unique_ptr<Scene> scene, SceneLoadHandle handle = {});

            void Clear();

            // 更新サイクル外で呼ぶ。追加待ちを含めて終了し、以後の操作を受け付けない。
            void Dispose();

            void BeginUpdateCycle();
            void EndUpdateCycle();

            void FixedUpdate();
            void FrameUpdate();
            void LateUpdate();

            void ForEachScene(const std::function<void(const Scene&)>& visitor) const;

            /// <summary>
            /// 指定された名前と型に一致するシーンを検索する
            /// </summary>
            /// <typeparam name="T">検索するシーンの型</typeparam>
            /// <param name="sceneName">検索するシーンの名前</param>
            /// <returns>該当するシーン。存在しない場合はnullptr</returns>
            template<typename T>
            requires std::is_base_of_v<Scene, T>
            [[nodiscard]] my::observer_ptr<T> Find(std::string_view sceneName) const
            {
                return FindSceneByType(sceneName, T::s_typeInfo);
            }

            /// <summary>
            /// Overlayによって更新が停止しているシーンがあるか判定する
            /// </summary>
            /// <returns>更新が停止しているシーンがある場合はtrue</returns>
            [[nodiscard]] bool HasSuspendedScenes() const
            {
                return !m_stack.empty() && UpdateBeginIndex() > 0;
            }

        private:
            /// <summary>
            /// スタックに格納されるシーンの情報を表す構造体
            /// </summary>
            struct SceneEntry
            {
                std::unique_ptr<Scene> scene;
                SceneMode mode = SceneMode::Additive;
                SceneLoadHandle owner;  // このシーンを追加したロード要求
            };

            /// <summary>
            /// 保留中の操作の種類を表す列挙型
            /// </summary>
            enum class PendingOperationType
            {
                Push,
                Pop,
                ReplaceAll,
                ReplaceBelowTop,
                Clear,
            };

            /// <summary>
            /// 保留中の操作の情報を表す構造体
            /// </summary>
            struct PendingOperation
            {
                PendingOperationType type;
                std::unique_ptr<Scene> scene;
                SceneMode mode = SceneMode::Additive;
                SceneLoadHandle handle;
            };

            /// <summary>
            /// シーンスタックの現在の状態を表す列挙型
            /// </summary>
            enum class Phase
            {
                Idle,
                Updating,
                Finishing,
                Disposed
            };

        private:
            std::vector<SceneEntry> m_stack;
            std::deque<PendingOperation> m_pendingOperations;

            Phase m_phase = Phase::Idle;

        private:
            void QueueScene(PendingOperationType type, std::unique_ptr<Scene> scene, SceneMode mode, SceneLoadHandle handle);

            void ApplyOperation(PendingOperation& operation);
            static void DiscardPending(PendingOperation& operation);

            void PushImmediate(std::unique_ptr<Scene> scene, SceneMode mode, const SceneLoadHandle& handle);
            void PopImmediate();
            void ReplaceBelowTopImmediate(std::unique_ptr<Scene> scene, const SceneLoadHandle& handle);
            void ClearImmediate();

            [[nodiscard]] my::observer_ptr<Scene> FindSceneByType(std::string_view sceneName, const my::type_info& typeInfo) const;

            [[nodiscard]] std::size_t UpdateBeginIndex() const;
        };
    }  // namespace Scene
}  // namespace System