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
            Applied, // 遷移シーンの下に切り替え先が入り、フェードインできる
            Failed,
        };

        /// <summary>
        /// メインスレッドで個別のロード要求の状態を確認するためのハンドル
        /// </summary>
        struct SceneLoadHandle
        {
            std::shared_ptr<SceneLoadStatus> pStatus;

            /// <summary>
            /// 結果取得
            /// </summary>
            /// <returns>ロードのステータス</returns>
            [[nodiscard]] SceneLoadStatus Get() const
            {
                return pStatus ? *pStatus : SceneLoadStatus::Failed;
            }
        };
    }  // namespace Scene
}  // namespace System
