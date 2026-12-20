#pragma once

#include "Engine/Common/TypeInfoMacro.h"
#include "GameScene.h"

namespace Game
{
    namespace Scene
    {
        class ResultScene : public GameScene
        {
            TYPE_INFO(ResultScene, &GameScene::s_typeInfo);

        public:
            ResultScene();

        private:
            void OnInitialize() override;
            void OnFinalize() override;

            void OnUpdate() override;
        };
    }  // namespace Scene
}  // namespace Game