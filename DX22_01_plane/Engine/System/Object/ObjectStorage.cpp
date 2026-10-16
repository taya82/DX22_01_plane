//インクルード=================================================
#include "ObjectStorage.h"

#include "engine/system/debug/Logger.h"
#include "engine/system/scene/Scene.h"

namespace System
{
    namespace Object
    {
        /// <summary>
        /// オブジェクトを生成する
        /// </summary>
        /// <param name="factory">生成処理</param>
        /// <returns>生成されたオブジェクトのポインタ。生成に失敗した場合はnullptr。</returns>
        my::observer_ptr<Object> ObjectStorage::Create(const std::function<std::unique_ptr<Object>()>& factory)
        {
            auto& state = GetState();

            std::lock_guard lock(state.mutex);

            auto object = factory();
            if (!object)
            {
                Debug::Logger::Error("Object factory returned nullptr");
                return nullptr;
            }

            auto scene = object->GetScene();
            if (!scene || scene->IsClosing())
            {
                Debug::Logger::Error("ObjectStorage requires a live scene");
                return nullptr;
            }

            const auto id = object->GetId();

            my::observer_ptr<Object> result(object);

            state.objects.emplace(id, Entry {std::move(object), false});

            result->Initialize();

            return Find(id);
        }

        /// <summary>
        /// 指定されたIDのオブジェクトを即時破棄する
        /// </summary>
        /// <param name="id">破棄するオブジェクトのID</param>
        void ObjectStorage::Destroy(Object::ID id)
        {
            auto& state = GetState();

            std::lock_guard lock(state.mutex);

            auto it = state.objects.find(id);
            if (it == state.objects.end() || it->second.destroying)
            {
                return;
            }
            it->second.destroying = true;

            auto object = my::observer_ptr<Object>(it->second.object);
            object->Finalize();

            // デストラクタからStorageを参照しても、不完全なEntryを見せない。
            auto owned = std::move(state.objects.at(id).object);
            state.objects.erase(id);
            owned.reset();
        }

        /// <summary>
        /// IDからオブジェクトを検索する
        /// </summary>
        /// <param name="id">検索するオブジェクトのID</param>
        /// <returns>オブジェクトのポインタ。見つからなかった場合はnullptr。</returns>
        my::observer_ptr<Object> ObjectStorage::Find(Object::ID id)
        {
            auto& state = GetState();

            std::lock_guard lock(state.mutex);

            const auto it = state.objects.find(id);
            return it == state.objects.end() ? nullptr : it->second.object.get();
        }
    }  // namespace Object
}  // namespace System
