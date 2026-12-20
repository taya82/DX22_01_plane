#pragma once

#include <my/observer_ptr.h>
#include <vector>

namespace Game
{
    namespace Object
    {
        class GameObject;

        // 検索する対象のゲームオブジェクトを収集する
        [[nodiscard]] std::vector<my::observer_ptr<GameObject>> CollectSearchTargets();
    }  // namespace Object
}  // namespace Game