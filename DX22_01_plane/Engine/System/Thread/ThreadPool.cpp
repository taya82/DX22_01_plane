//インクルード=================================================
#include "ThreadPool.h"

namespace System
{
    namespace Thread
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        ThreadPool::ThreadPool() :
            m_stop(false)
        {}

        /// <summary>
        /// ワーカースレッドの生成とタスクキューの初期化
        /// </summary>
        /// <param name="threads">生成するワーカースレッドの数</param>
        void ThreadPool::OnAwake(size_t threads)
        {
            for (size_t i = 0; i < threads; ++i)
            {
                m_workers.emplace_back(
                    [this](std::stop_token st)
                    {
                        while (true)
                        {
                            std::function<void()> task;
                            {
                                std::unique_lock<std::mutex> lock(this->m_mtx);

                                // stop_token を渡すことで、request_stop() 時にも自動で起床する
                                // 戻り値: タスクあり=true / stop要求かつタスクなし=false
                                this->m_condition.wait(lock,
                                                       st,
                                                       [this]
                                                       {
                                                           return !this->m_tasks.empty();
                                                       });

                                // stop要求 かつ タスクが空なら終了（残タスクは処理してから終了）
                                if (this->m_tasks.empty())
                                {
                                    return;
                                }

                                task = std::move(this->m_tasks.front());
                                this->m_tasks.pop();
                            }
                            task();
                        }
                    });
            }
        }

        /// <summary>
        /// ワーカースレッドの停止とリソースの解放
        /// </summary>
        void ThreadPool::OnDispose()
        {
            {
                std::unique_lock<std::mutex> lock(m_mtx);

                m_stop = true;
            }

            for (auto& w : m_workers)
            {
                w.request_stop();
            }

            m_workers.clear();
        }
    }  // namespace Thread
}  // namespace System