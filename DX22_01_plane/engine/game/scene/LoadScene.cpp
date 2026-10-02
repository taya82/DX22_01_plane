//インクルード=================================================
#include "LoadScene.h"

#include "SceneTypes.h"
#include "engine/System/Debug/DebugUI.h"
#include "engine/game/object/GameObjectContainer.h"
#include "engine/game/object/LoadSceneObject.h"
#include "engine/game/object/UICamera.h"
#include "engine/system/scene/SceneFactory.h"

// API
#include "engine/api/AudioManagerAPI.h"
#include "engine/api/InputManagerAPI.h"
#include "engine/api/SceneManagerAPI.h"

// シーンをファクトリーに登録
REGISTER_SCENE(Game::Scene::LoadScene);


namespace Game
{
    namespace Scene
    {
        /// <summary>
        /// シーンの名前を初期化
        /// </summary>
        LoadScene::LoadScene() :
            GameScene("LoadScene")
        {}

        /// <summary>
        /// ロードシーンの初期化
        /// </summary>
        void LoadScene::OnInitialize()
        {
            {
                // UICamera
                my::observer_ptr<Object::UICamera> uiCam =
                    m_container.AddGameObject<Object::UICamera>("UICamera", Core::Layer::SYSTEM, this);
                if (uiCam)
                {
                    uiCam->Initialize();
                    uiCam->Activation();
                }
            }

            auto load = m_container.AddGameObject<Object::LoadSceneObject>("loadscene", Core::Layer::UI, this);
            load->Initialize();
            load->Activation();
        }

        /// <summary>
        /// ロードシーンの終了処理
        /// </summary>
        void LoadScene::OnFinalize() {}

        /// <summary>
        /// ロードシーンの更新処理
        /// </summary>
        void LoadScene::OnUpdate() {}

    }  // namespace Scene
}  // namespace Game