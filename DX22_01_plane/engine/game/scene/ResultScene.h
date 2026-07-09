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

        private:
            void OnInitialize() override;
            void OnFinalize() override;

            void OnUpdate() override;

        public:
            ResultScene();

            void Draw() override;

            void SetScore();
        };
    }  // namespace Scene
}  // namespace Game