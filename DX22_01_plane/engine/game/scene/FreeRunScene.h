#pragma once

#include "BaseScene.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Scene
    {
        class FreeRunScene : public BaseScene
        {
            TYPE_INFO(FreeRunScene, &BaseScene::s_typeInfo);

        private:
            void OnInitialize() override;
            void OnFinalize() override;

            void OnUpdate() override;

        public:
            FreeRunScene();

            void Draw() override;
        };
    }  // namespace Scene
}  // namespace Game