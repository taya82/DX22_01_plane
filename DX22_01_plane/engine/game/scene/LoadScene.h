#pragma once

#include "GameScene.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Scene
    {
        class LoadScene : public GameScene
        {
            TYPE_INFO(LoadScene, &GameScene::s_typeInfo);

        public:
            LoadScene();

            void Draw() override;

        private:
            void OnInitialize() override;
            void OnFinalize() override;

            void OnUpdate() override;
        };
    }  // namespace Scene
}  // namespace Game