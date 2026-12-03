//インクルード=================================================
#include "ResultScene.h"

#include <cmath>
#include <iostream>

#include "Engine/Game/Component/Transform.h"
#include "Engine/Game/Object/GameObjectContainer.h"
#include "Engine/Game/Object/UICamera.h"
#include "Engine/Game/Object/UIObject.h"
#include "Engine/System/Scene/SceneFactory.h"
#include "GameScene.h"
#include "SceneTypes.h"

// API
#include "Engine/API/AudioManagerAPI.h"
#include "Engine/API/InputManagerAPI.h"
#include "Engine/API/SceneManagerAPI.h"

// シーンをファクトリーに登録
REGISTER_SCENE(Game::Scene::ResultScene);

namespace Game
{
    namespace Scene
    {
        /// <summary>
        /// シーンの名前を初期化
        /// </summary>
        ResultScene::ResultScene() :
            GameScene(RESULT_SCENE)
        {}

        /// <summary>
        /// リザルトシーンの初期化
        /// </summary>
        void ResultScene::OnInitialize()
        {
            API::Audio().StopAll();

            {
                // UICamera
                (void)m_container.AddGameObject<Object::UICamera>("UICamera", Core::Layer::SYSTEM, this);
            }
        }

        /// <summary>
        /// リザルトシーンの終了処理
        /// </summary>
        void ResultScene::OnFinalize() {}

        /// <summary>
        /// リザルトシーンの更新処理
        /// </summary>
        void ResultScene::OnUpdate()
        {
            if (API::Input().IsKeyTrigger(VK_RETURN))
            {
                (void)API::Scene().LoadScene(TITLE_SCENE, {LOAD_SCENE});
            }
        }
    }  // namespace Scene
}  // namespace Game
