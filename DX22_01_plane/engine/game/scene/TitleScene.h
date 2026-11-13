#pragma once

#include "GameScene.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Object
    {
        class UIObject;
    }

    namespace Scene
    {
        class TitleScene : public GameScene
        {
            TYPE_INFO(TitleScene, &GameScene::s_typeInfo);

        public:
            TitleScene();

        private:
            float m_logoPosY;
            bool m_isLogoMoving;
            float m_logoMoveCount;
            my::observer_ptr<Object::UIObject> m_logo;

        private:
            void OnInitialize() override;
            void OnFinalize() override;

            void OnUpdate() override;
        };
    }  // namespace Scene
}  // namespace Game