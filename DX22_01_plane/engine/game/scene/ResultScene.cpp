//インクルード=================================================
#include "ResultScene.h"

#include <cmath>
#include <iostream>

#include "GameScene.h"
#include "SceneTypes.h"
#include "engine/game/component/Transform.h"
#include "engine/game/object/GameObjectContainer.h"
#include "engine/game/object/UICamera.h"
#include "engine/game/object/UIObject.h"
#include "engine/system/scene/SceneFactory.h"

// API
#include "engine/api/AudioManagerAPI.h"
#include "engine/api/InputManagerAPI.h"
#include "engine/api/SceneManagerAPI.h"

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
                API::Scene().LoadAndChangeScene(TITLE_SCENE, {LOAD_SCENE});
            }
        }
    }  // namespace Scene
}  // namespace Game