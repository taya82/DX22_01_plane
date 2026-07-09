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

        private:
            void OnInitialize() override;
            void OnFinalize() override;

            void OnUpdate() override;

        public:
            TitleScene();

            void Draw() override;
        };
    }  // namespace Scene
}  // namespace Game