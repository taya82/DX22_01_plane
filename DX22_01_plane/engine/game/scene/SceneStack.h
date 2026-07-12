#pragma once

#include <cstddef>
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
        /// <para>シーンのスタックを管理するクラス</para>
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

        private:
            std::vector<SceneEntry> m_stack;

        private:
            [[nodiscard]] size_t UpdateBeginIndex() const;

        public:
            SceneStack();

            void Push(std::unique_ptr<BaseScene> scene, SceneMode mode, bool isInitialized = false);
            void Pop();

            void Clear();

            void FixedUpdate();
            void EndFixedStep();
            void FrameUpdate();
            void LateUpdate();
            void Refresh();

            void DrawAll();

            [[nodiscard]] auto FindScene(std::string_view sceneName) -> my::observer_ptr<BaseScene>;
        };
    }  // namespace Scene
}  // namespace Game
