#pragma once

#include "BaseScene.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Scene
    {
        class GameScene : public BaseScene
        {
            TYPE_INFO(GameScene, &BaseScene::s_typeInfo);

        private:
            inline static float time = 0;
            int poleCount            = 0;

            int clearCnt = 20;

        private:
            void OnInitialize() override;
            void OnFinalize() override;

            void OnUpdate() override;

        public:
            GameScene();

            void Draw() override;

            static float GetScore()
            {
                return time;
            }
        };
    }  // namespace Scene
}  // namespace Game