#pragma once

#include "BaseScene.h"

namespace Game
{
    namespace Scene
    {
        class TitleScene : public BaseScene
        {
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