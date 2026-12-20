#pragma once

#include <utility>

#include "ISingleton.h"

namespace Common
{
    /// <summary>
    /// シングルトンパターンを実装するためのテンプレート基底クラス
    /// </summary>
    /// <typeparam name="T">派生クラスの型</typeparam>
    template<typename T>
    class Singleton : public ISingleton
    {
    public:
        /// <summary>
        /// シングルトンインスタンスを初期化する関数
        /// </summary>
        /// <typeparam name="Args">初期化に使用する引数の型</typeparam>
        /// <param name="args">初期化に使用する引数</param>
        template<typename... Args>
        void Awake(Args&&... args)
        {
            static_cast<T*>(this)->OnAwake(std::forward<Args>(args)...);
        }

        /// <summary>
        /// シングルトンの後片付けを行う関数
        /// </summary>
        void Dispose() override
        {
            static_cast<T*>(this)->OnDispose();
        }

        /// <summary>
        /// シングルトンインスタンスを取得する
        /// </summary>
        /// <returns>シングルトンインスタンスの参照</returns>
        static T& GetInstance()
        {
            static T instance;
            return instance;
        }

    public:
        Singleton(const Singleton&)            = delete;
        Singleton& operator=(const Singleton&) = delete;
        Singleton(Singleton&&)                 = delete;
        Singleton& operator=(Singleton&&)      = delete;

    protected:
        Singleton()          = default;
        virtual ~Singleton() = default;

        // 必要なら派生クラスで実装する
        template<typename... Args>
        void OnAwake(Args&&... args)
        {}
        void OnDispose() {}
    };
}  // namespace Common