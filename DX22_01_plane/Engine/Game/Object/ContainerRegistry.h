#pragma once

#include <my/observer_ptr.h>
#include <vector>

#include "engine/common/NonCopyable.h"

namespace Game
{
    namespace Object
    {
        class GameObject;
        class GameObjectContainer;

        /// <summary>
        /// ゲームオブジェクトコンテナのレジストリ
        /// </summary>
        class ContainerRegistry : private Common::NonCopyable
        {
        public:
            ContainerRegistry() = delete;

            static void RegisterContainer(GameObjectContainer& container);
            static void UnregisterContainer(GameObjectContainer& container);

            [[nodiscard]] static std::vector<my::observer_ptr<GameObject>> CollectAll();

        private:
            static std::vector<my::observer_ptr<GameObjectContainer>>& Containers()
            {
                static std::vector<my::observer_ptr<GameObjectContainer>> containers;
                return containers;
            }
        };
    }  // namespace Object
}  // namespace Game