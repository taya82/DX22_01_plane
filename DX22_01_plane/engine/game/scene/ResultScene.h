#pragma once

#include "GameScene.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Scene
    {
        class ResultScene : public GameScene
        {
            TYPE_INFO(ResultScene, &GameScene::s_typeInfo);

        public:
            ResultScene();

            void Draw() override;

            void SetScore();

        private:
            void OnInitialize() override;
            void OnFinalize() override;

            void OnUpdate() override;
        };
    }  // namespace Scene
}  // namespace Game