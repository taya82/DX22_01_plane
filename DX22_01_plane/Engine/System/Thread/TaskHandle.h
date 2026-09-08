#pragma once

#include <future>
#include <stop_token>

namespace System
{
    namespace Thread
    {
        /// <summary>
        /// タスクハンドル
        /// </summary>
        template<typename T>
        struct TaskHandle
        {
            std::future<T> future;
            std::stop_source stopSource;

            // キャンセル実行
            bool RequestStop()
            {
                return stopSource.request_stop();
            }

            // キャンセルされたか確認
            bool StopRequested() const
            {
                return stopSource.stop_requested();
            }

            // 結果取得（futureへのショートカット）
            T Get()
            {
                return future.get();
            }
            void Wait() const
            {
                future.wait();
            }
            template<typename Rep, typename Period>
            std::future_status WaitFor(const std::chrono::duration<Rep, Period>& timeout_duration) const
            {
                return future.wait_for(timeout_duration);
            }
        };
    }  // namespace Thread
}  // namespace System