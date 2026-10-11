#pragma once

#include <memory>
#include <mutex>
#include <unordered_map>
#include <utility>

#include "Object.h"
#include "engine/common/NonCopyable.h"

namespace System
{
    namespace Object
    {
        /// <summary>
        /// オブジェクトの生成・検索・破棄を管理するストレージクラス
        /// </summary>
        class ObjectStorage : private Common::NonCopyable
        {
        public:
            ObjectStorage() = delete;

            // オブジェクトの生成
            [[nodiscard]] static my::observer_ptr<Object> Create(
                const std::function<std::unique_ptr<Object>()>& factory);

            [[nodiscard]] static my::observer_ptr<Object> Find(Object::ID id);

            static void Destroy(Object::ID id);

        private:
            /// <summary>
            /// ObjectStorageの内部状態を表す構造体
            /// </summary>
            struct Entry
            {
                std::unique_ptr<Object> object;
                bool destroying;
            };

            /// <summary>
            /// 内部で使う変数をまとめた構造体
            /// </summary>
            struct State
            {
                std::recursive_mutex mutex;
                std::unordered_map<Object::ID, Entry> objects;
            };

        private:
            static State& GetState()
            {
                static State state;
                return state;
            }
        };
    }  // namespace Object
}  // namespace System
