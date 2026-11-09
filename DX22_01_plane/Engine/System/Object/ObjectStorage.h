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

            static void Destroy(Object::ID id);

            [[nodiscard]] static my::observer_ptr<Object> Find(Object::ID id);

        private:
            /// <summary>
            /// ObjectStorageの内部状態を表す構造体
            /// </summary>
            struct Entry
            {
                std::unique_ptr<Object> object;
                bool destroying;
            };

        private:
            static inline std::unordered_map<Object::ID, Entry> s_objects;
        };
    }  // namespace Object
}  // namespace System
