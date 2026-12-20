//インクルード=================================================
#include "LoadScene.h"

#include "Engine/Game/Object/GameObjectContainer.h"
#include "Engine/Game/Object/LoadSceneObject.h"
#include "Engine/Game/Object/UICamera.h"
#include "Engine/Graphics/Assets/AssetLoader.h"
#include "Engine/System/Scene/SceneFactory.h"
#include "SceneTypes.h"

// API
#include "Engine/API/SceneManagerAPI.h"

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
            GameScene(LOAD_SCENE)
        {}

        /// <summary>
        /// ロードシーンの初期化
        /// </summary>
        void LoadScene::OnInitialize()
        {
            // フェードの進行を遷移先のロード状態に合わせる。
            m_container.AddGameObject<Object::UICamera>("UICamera", Core::Layer::SYSTEM, this);
            m_loadHandle = API::Scene().GetTransitionLoadHandle();

            m_loadingUI = m_container.AddGameObject<Object::LoadSceneObject>("loadscene", Core::Layer::UI, this);
            if (!m_loadingUI)
            {
                return;
            }

            m_loadingUI->SetTextures({.background = Graphics::Assets::LoadTexture("Assets/Texture/White.png"),
                                      .ground     = Graphics::Assets::LoadTexture("Assets/Sprite/LoadingGround.png"),
                                      .pebbles    = Graphics::Assets::LoadTexture("Assets/Sprite/LoadingPebbles.png"),
                                      .dust       = Graphics::Assets::LoadTexture("Assets/Sprite/LoadingDust.png"),
                                      .car        = Graphics::Assets::LoadTexture("Assets/Sprite/LoadingCar.png"),
                                      .travelText = Graphics::Assets::LoadTexture("Assets/Sprite/LoadingTravelText.png")});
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
                        API::Scene().ChangeLoadedScene(m_loadHandle);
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
