#pragma once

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
            singleton.Awake(std::forward<Args>(args)...);
            s_singletons.emplace_back(&singleton);
        }

        /// <summary>
        /// 登録されたすべてのシングルトンを破棄する
        /// </summary>
        static void DisposeAll()
        {
            for (auto it = s_singletons.rbegin(); it != s_singletons.rend(); ++it)
            {
                if (*it)
                {
                    (*it)->Dispose();
                }
            }

            s_singletons.clear();
        }

    private:
        static inline std::vector<my::observer_ptr<ISingleton>> s_singletons;  // 登録されたシングルトンのリスト
    };

    void AwakeAllSingletons();    // アプリケーション開始時に呼び出す関数
    void DisposeAllSingletons();  // アプリケーション終了時に呼び出す関数
}  // namespace Common