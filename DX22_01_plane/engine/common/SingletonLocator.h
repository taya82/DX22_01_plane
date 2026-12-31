#pragma once

#include <exception>
#include <my/observer_ptr.h>
#include <type_traits>
#include <vector>

#include "Singleton.h"

namespace Common
{
    /// <summary>
    /// シングルトンのロケータークラス
    /// </summary>
    class SingletonLocator
    {
    public:
        /// <summary>
        /// シングルトンを登録する
        /// </summary>
        /// <typeparam name="T">シングルトンの型</typeparam>
        /// <typeparam name="Args">シングルトンの初期化に必要な引数の型</typeparam>
        /// <param name="singleton">シングルトンのインスタンス</param>
        /// <param name="args">シングルトンの初期化に必要な引数</param>
        template<typename T, typename... Args>
        requires std::is_base_of_v<ISingleton, T>
        static void Register(T& singleton, Args&&... args)
        {
            // Awakeの途中で例外が発生しても、取得済みのリソースを解放する
            s_singletons.emplace_back(&singleton);
            singleton.Awake(std::forward<Args>(args)...);
        }

        /// <summary>
        /// 登録されたすべてのシングルトンを破棄する
        /// </summary>
        static void DisposeAll()
        {
            std::exception_ptr firstError;
            for (auto it = s_singletons.rbegin(); it != s_singletons.rend(); ++it)
            {
                try
                {
                    (*it)->Dispose();
                }
                catch (...)
                {
                    if (!firstError)
                    {
                        firstError = std::current_exception();
                    }
                }
            }

            s_singletons.clear();
            if (firstError)
            {
                std::rethrow_exception(firstError);
            }
        }

    private:
        static inline std::vector<my::observer_ptr<ISingleton>> s_singletons;  // 登録されたシングルトンのリスト
    };

    [[nodiscard]] bool AwakeAllSingletons();
    void DisposeAllSingletons();
}  // namespace Common
