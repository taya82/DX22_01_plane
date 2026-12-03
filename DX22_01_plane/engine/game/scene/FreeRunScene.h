#pragma once

#include <my/observer_ptr.h>

#include "Engine/Common/TypeInfoMacro.h"
#include "GameScene.h"

namespace Game
{
    namespace Scene
    {
        class FreeRunScene : public GameScene
        {
            TYPE_INFO(FreeRunScene, &GameScene::s_typeInfo);

        public:
            FreeRunScene();

        protected:
            [[nodiscard]] bool OnLoadAsync() override;

        private:
            void OnInitialize() override;
            void OnUpdate() override;

            void OnResume() override;
        };
    }  // namespace Scene
}  // namespace Game
