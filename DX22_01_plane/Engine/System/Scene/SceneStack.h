#pragma once

#include <cstddef>
#include <functional>
#include <deque>
#include <memory>
#include <my/observer_ptr.h>
#include <my/type_info.h>
#include <string_view>
#include <type_traits>
#include <vector>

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
            Overlay,   // 追加したシーンのみを更新する
        };

        /// <summary>
        /// <para>シーンをスタックで管理するクラス</para>
        /// <para>シーンの追加・削除・更新を行う</para>
        /// </summary>
        class SceneStack : private Common::NonCopyable
        {
        public:
            SceneStack();

            void Push(std::unique_ptr<Scene> scene, SceneMode mode, bool isInitialized = false);
            void Pop();

            void Clear();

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
            /// <returns>該当するシーン。存在しなければnullptr</returns>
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
            };

            /// <summary>
            /// 保留中の操作の種類を表す列挙型
            /// </summary>
            enum class PendingOperationType
            {
                Push,
                Pop,
                Clear,
            };

            /// <summary>
            /// 保留中の操作の情報を表す構造体
            /// </summary>
            struct PendingOperation
            {
                PendingOperationType type;
                std::unique_ptr<Scene> scene;
                SceneMode mode   = SceneMode::Additive;
                bool initialized = false;
            };

        private:
            std::vector<SceneEntry> m_stack;
            std::deque<PendingOperation> m_pendingOperations;
            bool m_isUpdateCycleActive = false;

        private:
            void PushImmediate(std::unique_ptr<Scene> scene, SceneMode mode, bool isInitialized);
            void PopImmediate();
            void ClearImmediate();

            [[nodiscard]] my::observer_ptr<Scene> FindSceneByType(std::string_view sceneName,
                                                                  const my::type_info& typeInfo) const;

            [[nodiscard]] size_t UpdateBeginIndex() const;
        };
    }  // namespace Scene
}  // namespace System