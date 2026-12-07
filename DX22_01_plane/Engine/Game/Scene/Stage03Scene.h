#pragma once

#include "TimeAttackScene.h"

namespace Game
{
    namespace Scene
    {
        /// <summary>
        /// 南側の砂丘を越えるタイムアタック第3ステージ
        /// </summary>
        class Stage03Scene : public TimeAttackScene
        {
            TYPE_INFO(Stage03Scene, &TimeAttackScene::s_typeInfo);

        public:
            Stage03Scene();
        };
    }  // namespace Scene
}  // namespace Game
