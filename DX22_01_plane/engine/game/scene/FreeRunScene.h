#pragma once

#include <my/observer_ptr.h>

#include "BaseScene.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Object
    {
        class SuspensionUI;
    }

    namespace Scene
    {
        class FreeRunScene : public BaseScene
        {
            TYPE_INFO(FreeRunScene, &BaseScene::s_typeInfo);

        private:
            my::observer_ptr<Object::SuspensionUI> m_pSuspensionUI;

        private:
            void OnInitialize() override;
            void OnFinalize() override;
            void OnUpdate() override;

        public:
            FreeRunScene();

            void Draw() override;
        };
    }  // namespace Scene
}  // namespace Game
