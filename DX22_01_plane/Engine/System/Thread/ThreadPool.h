#pragma once

#include <condition_variable>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <stop_token>
#include <thread>
#include <type_traits>
#include <vector>

#include "TaskHandle.h"
#include "engine/common/Singleton.h"

namespace System
{
    namespace Thread
    {
        /// <summary>
        /// <para>スレッドプールクラス</para>
        /// <para>追加されたタスク（関数）をワーカースレッドで実行する</para>
        /// </summary>
        class ThreadPool : public Common::Singleton<ThreadPool>
        {
            friend class Common::Singleton<ThreadPool>;

        public:
            void OnAwake(size_t threads);
            void OnDispose();

            // --- タスク追加メソッド ---
            // Fが stop_token を引数に取るかどうかで分岐

            /// <summary>
            /// タスクをキューに追加する（stop_token を受け取る関数用）
            /// </summary>
            /// <typeparam name="F">実行する関数の型</typeparam>
            /// <typeparam name="Args">関数に渡す引数の型</typeparam>
            /// <param name="f">実行する関数</param>
            /// <param name="args">関数に渡す引数</param>
            /// <returns>タスクハンドル（結果取得やキャンセルに使用）</returns>
            template<typename F, typename... Args>
            requires(std::is_invocable_v<F, std::stop_token, Args...>)
            [[nodiscard]] auto Enqueue(F&& f, Args&&... args)
            {
                using return_type = typename std::invoke_result<F, std::stop_token, Args...>::type;

                std::stop_source ss;
                std::stop_token st = ss.get_token();

                auto promise                 = std::make_shared<std::promise<return_type>>();
                std::future<return_type> res = promise->get_future();  // ← これを返す

                {
                    std::unique_lock<std::mutex> lock(m_mtx);
                    if (m_stop)
                    {
                        throw std::runtime_error("enqueue on stopped ThreadPool");
                    }

                    m_tasks.emplace(
                        [promise,
                         st,
                         f    = std::forward<F>(f),
                         args = std::make_tuple(std::forward<Args>(args)...)]() mutable  // argsをキャプチャ
                        {
                            if (st.stop_requested())
                            {
                                promise->set_exception(std::make_exception_ptr(std::runtime_error("Task cancelled")));
                                return;
                            }
                            try
                            {
                                if constexpr (std::is_void_v<return_type>)
                                {
                                    std::apply(
                                        [&](auto&&... a)
                                        {
                                            f(st, std::forward<decltype(a)>(a)...);
                                        },
                                        args);
                                    promise->set_value();
                                }
                                else
                                {
                                    promise->set_value(std::apply(
                                        [&](auto&&... a)
                                        {
                                            return f(st, std::forward<decltype(a)>(a)...);
                                        },
                                        args));
                                }
                            }
                            catch (...)
                            {
                                promise->set_exception(std::current_exception());
                            }
                        });
                }

                m_condition.notify_one();
                return TaskHandle<return_type> {std::move(res), std::move(ss)};
            }

            /// <summary>
            /// タスクをキューに追加する（stop_token を受け取らない関数用）
            /// </summary>
            /// <typeparam name="F">実行する関数の型</typeparam>
            /// <typeparam name="Args">関数に渡す引数の型</typeparam>
            /// <param name="f">実行する関数</param>
            /// <param name="args">関数に渡す引数</param>
            /// <returns>タスクハンドル（結果取得やキャンセルに使用）</returns>
            template<typename F, typename... Args>
            requires(!std::is_invocable_v<F, std::stop_token, Args...>)
            [[nodiscard]] auto Enqueue(F&& f, Args&&... args)
            {
                using return_type = typename std::invoke_result<F, Args...>::type;

                std::stop_source ss;
                std::stop_token st = ss.get_token();

                auto promise                 = std::make_shared<std::promise<return_type>>();
                std::future<return_type> res = promise->get_future();

                {
                    std::unique_lock<std::mutex> lock(m_mtx);
                    if (m_stop)
                    {
                        throw std::runtime_error("enqueue on stopped ThreadPool");
                    }

                    m_tasks.emplace(
                        [promise,
                         st,
                         f    = std::forward<F>(f),
                         args = std::make_tuple(std::forward<Args>(args)...)]() mutable
                        {
                            if (st.stop_requested())
                            {
                                promise->set_exception(std::make_exception_ptr(std::runtime_error("Task cancelled")));
                                return;
                            }
                            try
                            {
                                if constexpr (std::is_void_v<return_type>)
                                {
                                    std::apply(
                                        [&](auto&&... a)
                                        {
                                            f(std::forward<decltype(a)>(a)...);
                                        },
                                        args);  // stなし
                                    promise->set_value();
                                }
                                else
                                {
                                    promise->set_value(std::apply(
                                        [&](auto&&... a)
                                        {
                                            return f(std::forward<decltype(a)>(a)...);
                                        },
                                        args));  // stなし
                                }
                            }
                            catch (...)
                            {
                                promise->set_exception(std::current_exception());
                            }
                        });
                }

                m_condition.notify_one();
                return TaskHandle<return_type> {std::move(res), std::move(ss)};
            }

        private:
            std::vector<std::jthread> m_workers;        // ワーカースレッド（タスクを処理するスレッドの配列）
            std::queue<std::function<void()>> m_tasks;  // 実行待ちタスクのキュー
            std::condition_variable_any m_condition;    // タスク追加・終了をワーカーに通知する条件変数
            std::mutex m_mtx;                           // キューとフラグへのアクセスを保護するミューテックス
            bool m_stop;                                // OnDispose() 呼び出し時に true になる終了フラグ

        private:
            ThreadPool();
            ~ThreadPool() = default;
        };
    }  // namespace Thread
}  // namespace System