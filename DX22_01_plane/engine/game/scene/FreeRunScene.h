#pragma once

#include <my/observer_ptr.h>

#include "GameScene.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Scene
    {
        class FreeRunScene : public GameScene
        {
            TYPE_INFO(FreeRunScene, &GameScene::s_typeInfo);

        public:
            FreeRunScene();

        private:
            void OnInitialize() override;
            void OnUpdate() override;
        };
    }  // namespace Scene
}  // namespace Game
