#pragma once

#include <cstddef>
#include <deque>
#include <memory>
#include <my/observer_ptr.h>
#include <string_view>
#include <vector>

#include "engine/common/NonCopyable.h"

namespace Game
{
    namespace Scene
    {
        class BaseScene;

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
        /// <para>シーンの追加・削除・更新・描画を行う</para>
        /// </summary>
        class SceneStack : private Common::NonCopyable
        {
        private:
            struct SceneEntry
            {
                std::unique_ptr<BaseScene> scene;
                SceneMode mode = SceneMode::Additive;
            };

            enum class PendingOperationType
            {
                Push,
                Pop,
                Clear,
            };

            struct PendingOperation
            {
                PendingOperationType type;
                std::unique_ptr<BaseScene> scene;
                SceneMode mode   = SceneMode::Additive;
                bool initialized = false;
            };

        private:
            std::vector<SceneEntry> m_stack;
            std::deque<PendingOperation> m_pendingOperations;
            bool m_isUpdateCycleActive = false;

        private:
            void PushImmediate(std::unique_ptr<BaseScene> scene, SceneMode mode, bool isInitialized);
            void PopImmediate();
            void ClearImmediate();

            [[nodiscard]] size_t UpdateBeginIndex() const;

        public:
            SceneStack();

            void Push(std::unique_ptr<BaseScene> scene, SceneMode mode, bool isInitialized = false);
            void Pop();

            void Clear();

            void BeginUpdateCycle();
            void EndUpdateCycle();

            void FixedUpdate();
            void EndFixedStep();
            void FrameUpdate();
            void LateUpdate();
            void Refresh();

            void DrawAll();

            [[nodiscard]] auto FindScene(std::string_view sceneName) -> my::observer_ptr<BaseScene>;

            /// <summary>
            /// Overlayによって更新が停止しているシーンがあるか判定する
            /// </summary>
            /// <returns>更新が停止しているシーンがある場合はtrue</returns>
            [[nodiscard]] bool HasSuspendedScenes() const
            {
                return !m_stack.empty() && UpdateBeginIndex() > 0;
            }
        };
    }  // namespace Scene
}  // namespace Game