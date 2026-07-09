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

        private:
            void OnInitialize() override;
            void OnFinalize() override;

            void OnUpdate() override;

        public:
            LoadScene();

            void Draw() override;
        };
    }  // namespace Scene
}  // namespace Game