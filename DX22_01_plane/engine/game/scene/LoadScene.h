#pragma once

#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/System/Scene/SceneLoadHandle.h"
#include "GameScene.h"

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

        public:
            // --- ゲッター ---

            [[nodiscard]] float GetSourceFadeProgress() const;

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
