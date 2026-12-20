#pragma once

#include "TimeAttackScene.h"

namespace Game
{
    namespace Scene
    {
        /// <summary>
        /// 西側の連続したうねりを走るタイムアタック第2ステージ
        /// </summary>
        class Stage02Scene : public TimeAttackScene
        {
            TYPE_INFO(Stage02Scene, &TimeAttackScene::s_typeInfo);

        public:
            Stage02Scene();
        };
    }  // namespace Scene
}  // namespace Game
