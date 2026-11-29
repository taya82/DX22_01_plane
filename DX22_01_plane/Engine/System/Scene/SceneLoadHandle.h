#pragma once

#include <memory>

namespace System
{
    namespace Scene
    {
        /// <summary>
        /// シーンロードの状態
        /// </summary>
        enum class SceneLoadStatus
        {
            Loading,
            Ready,   // 初期化が完了し、切り替えを待っている
            Queued,  // スタックへの反映を予約済み
            Failed
        };

        /// <summary>
        /// メインスレッドで個別のロード要求の状態を確認するためのハンドル
        /// </summary>
        struct SceneLoadHandle
        {
            [[nodiscard]] SceneLoadStatus GetStatus() const
            {
                return m_status ? *m_status : SceneLoadStatus::Failed;
            }

        private:
            friend class SceneManager;

            std::shared_ptr<SceneLoadStatus> m_status;
        };
    }  // namespace Scene
}  // namespace System
