#pragma once

#include "BaseScene.h"

namespace Game
{
    namespace Scene
    {
        class LoadScene : public BaseScene
        {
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