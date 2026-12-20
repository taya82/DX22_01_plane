#pragma once

#include "TimeAttackScene.h"

namespace Game
{
    namespace Scene
    {
        /// <summary>
        /// 台地を右回りに折り返すタイムアタック第1ステージ
        /// </summary>
        class Stage01Scene : public TimeAttackScene
        {
            TYPE_INFO(Stage01Scene, &TimeAttackScene::s_typeInfo);

        public:
            Stage01Scene();
        };
    }  // namespace Scene
}  // namespace Game
