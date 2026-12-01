#pragma once

#include "GameScene.h"
#include "engine/common/TypeInfoMacro.h"
#include "engine/system/scene/SceneLoadHandle.h"

namespace Game
{
    namespace Object
    {
        class LoadSceneObject;
    }

    namespace Scene
    {
        class LoadScene : public GameScene
        {
            TYPE_INFO(LoadScene, &GameScene::s_typeInfo);

        public:
            LoadScene();

        private:
            System::Scene::SceneLoadHandle m_loadHandle;
            my::observer_ptr<Object::LoadSceneObject> m_loadingUI;

        private:
            void OnInitialize() override;
            void OnFinalize() override;

            void OnUpdate() override;
        };
    }  // namespace Scene
}  // namespace Game
