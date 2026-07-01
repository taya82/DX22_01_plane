#pragma once

#include "BaseScene.h"

namespace Game
{
    namespace Scene
    {
        class ResultScene : public BaseScene
        {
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