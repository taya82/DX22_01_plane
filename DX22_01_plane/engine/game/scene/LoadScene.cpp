//インクルード=================================================
#include "LoadScene.h"

#include "SceneTypes.h"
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
                (void)m_container.AddGameObject<Object::UICamera>("UICamera", Core::Layer::SYSTEM, this);
            }

            m_loadHandle = API::Scene().GetTransitionLoadHandle();
            m_loadingUI  = m_container.AddGameObject<Object::LoadSceneObject>("loadscene", Core::Layer::UI, this);
        }

        /// <summary>
        /// ロードシーンの終了処理
        /// </summary>
        void LoadScene::OnFinalize() {}

        /// <summary>
        /// ロードシーンの更新処理
        /// </summary>
        void LoadScene::OnUpdate()
        {
            using System::Scene::SceneLoadStatus;
            switch (m_loadHandle.Get())
            {
                case SceneLoadStatus::Ready:
                    if (!m_loadingUI || m_loadingUI->UpdateExitFade())
                    {
                        (void)API::Scene().ChangeLoadedScene(m_loadHandle);
                    }
                    break;

                case SceneLoadStatus::Applied:
                    if (!m_loadingUI || m_loadingUI->UpdateGameFadeIn())
                    {
                        API::Scene().RemoveScene();
                    }
                    break;

                default:
                    break;
            }
        }
    }  // namespace Scene
}  // namespace Game
