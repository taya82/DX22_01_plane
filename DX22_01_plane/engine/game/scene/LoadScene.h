#pragma once

#include "BaseScene.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Scene
    {
        class LoadScene : public BaseScene
        {
            TYPE_INFO(LoadScene, &BaseScene::s_typeInfo);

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