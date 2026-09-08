#pragma once

#include "GameScene.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Scene
    {
        class TitleScene : public GameScene
        {
            TYPE_INFO(TitleScene, &GameScene::s_typeInfo);

        public:
            TitleScene();

            void Draw() override;

        private:
            void OnInitialize() override;
            void OnFinalize() override;

            void OnUpdate() override;
        };
    }  // namespace Scene
}  // namespace Game