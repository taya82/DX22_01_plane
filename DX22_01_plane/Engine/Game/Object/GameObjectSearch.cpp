//インクルード=================================================
#include "GameObjectSearch.h"

#include "GameObjectContainer.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// 検索する対象のゲームオブジェクトを収集する
        /// </summary>
        /// <returns>検索対象のゲームオブジェクトのリスト</returns>
        std::vector<my::observer_ptr<GameObject>> CollectSearchTargets()
        {
            return GameObjectContainer::CollectGameObjectsFromAllContainers();
        }
    }  // namespace Object
}  // namespace Game
