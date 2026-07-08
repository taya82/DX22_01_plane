//インクルード=================================================
#include "GameObjectRegistry.h"

#include "GameObjectContainer.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// 有効なコンテナを登録する
        /// </summary>
        /// <param name="container">登録するコンテナ</param>
        void GameObjectRegistry::RegisterContainer(GameObjectContainer& container)
        {
            auto& containers = Containers();

            my::observer_ptr<GameObjectContainer> ptr = &container;

            if (std::ranges::find(containers, ptr) == containers.end())
            {
                containers.emplace_back(ptr);
            }
        }

        /// <summary>
        /// 無効になるコンテナを登録解除する
        /// </summary>
        /// <param name="container">登録解除するコンテナ</param>
        void GameObjectRegistry::UnregisterContainer(GameObjectContainer& container)
        {
            auto& containers = Containers();

            my::observer_ptr<GameObjectContainer> ptr = &container;
            std::erase(containers, ptr);
        }

        /// <summary>
        /// 登録されている全てのコンテナからゲームオブジェクトを収集する
        /// </summary>
        /// <returns>収集されたゲームオブジェクトのリスト</returns>
        std::vector<my::observer_ptr<GameObject>> GameObjectRegistry::CollectAll()
        {
            std::vector<my::observer_ptr<GameObject>> result;

            auto& containers = Containers();

            for (auto it = containers.rbegin(); it != containers.rend(); ++it)
            {
                if (!*it)
                {
                    continue;
                }

                auto objects = (*it)->CollectAllGameObjects();
                result.insert(result.end(), objects.begin(), objects.end());
            }

            return result;
        }

        /// <summary>
        /// GameObject::Find系の検索対象となる、登録済みのゲームオブジェクトを収集する。
        /// </summary>
        /// <remarks>
        /// GameObject.h に GameObjectRegistry.h を含めないための橋渡し関数。
        /// </remarks>
        /// <returns>検索対象となるゲームオブジェクトのポインタ配列</returns>
        std::vector<my::observer_ptr<GameObject>> CollectRegisteredGameObjects()
        {
            return GameObjectRegistry::CollectAll();
        }
    }  // namespace Object
}  // namespace Game