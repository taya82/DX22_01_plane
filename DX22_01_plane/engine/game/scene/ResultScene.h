#pragma once

#include "BaseScene.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Scene
    {
        class ResultScene : public BaseScene
        {
            TYPE_INFO(ResultScene, &BaseScene::s_typeInfo);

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