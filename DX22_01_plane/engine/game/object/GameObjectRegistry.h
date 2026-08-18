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
        /// ゲームオブジェクトのレジストリ
        /// </summary>
        class GameObjectRegistry : private Common::NonCopyable
        {
        public:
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