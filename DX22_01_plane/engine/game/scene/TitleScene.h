#pragma once

#include "BaseScene.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Scene
    {
        class TitleScene : public BaseScene
        {
            TYPE_INFO(TitleScene, &BaseScene::s_typeInfo);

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