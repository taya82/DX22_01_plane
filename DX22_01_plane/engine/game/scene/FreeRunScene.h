#pragma once

#include <my/observer_ptr.h>

#include "GameScene.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Object
    {
        class SuspensionUI;
    }

    namespace Scene
    {
        class FreeRunScene : public GameScene
        {
            TYPE_INFO(FreeRunScene, &GameScene::s_typeInfo);

        public:
            FreeRunScene();

            void Draw() override;

        private:
            my::observer_ptr<Object::SuspensionUI> m_pSuspensionUI;

        private:
            void OnInitialize() override;
            void OnFinalize() override;
            void OnUpdate() override;
        };
    }  // namespace Scene
}  // namespace Game
