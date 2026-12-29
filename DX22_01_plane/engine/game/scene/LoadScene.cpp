//インクルード=================================================
#include "LoadScene.h"

#include "Engine/Game/Object/GameObjectContainer.h"
#include "Engine/Game/Object/LoadSceneObject.h"
#include "Engine/Game/Object/UICamera.h"
#include "Engine/Graphics/Assets/AssetLoader.h"
#include "Engine/Graphics/Assets/ShaderType.h"
#include "Engine/System/Debug/Logger.h"
#include "Engine/System/Scene/SceneFactory.h"
#include "SceneTypes.h"
#include "UIAssets.h"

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
            using Graphics::Assets::ShaderType;

            // フェードの進行を遷移先のロード状態に合わせる。
            m_container.AddGameObject<Object::UICamera>("UICamera", Core::Layer::SYSTEM, this);
            m_loadHandle = API::Scene().GetTransitionLoadHandle();

            // 遷移用のシーンはOnLoadAsyncを経由しないため、ここで一度だけ読み込む。
            const auto vertexShader = Graphics::Assets::LoadShader(ShaderType::Vertex, UIAssets::VS_UNLIT);
            const auto pixelShader  = Graphics::Assets::LoadShader(ShaderType::Pixel, UIAssets::PS_UNLIT);
            if (!vertexShader || !pixelShader)
            {
                System::Debug::Logger::Warn("Failed to load loading screen shaders");
                return;
            }

            m_loadingUI = m_container.AddGameObject<Object::LoadSceneObject>("loadscene", Core::Layer::UI, this);
            if (!m_loadingUI)
            {
                return;
            }

            m_loadingUI->SetShaders(vertexShader, pixelShader);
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

        /// <summary>
        /// 遷移元のUIに適用する暗転率を取得する
        /// </summary>
        float LoadScene::GetSourceFadeProgress() const
        {
            return m_loadingUI ? m_loadingUI->GetSourceFadeProgress() : 0.0f;
        }
    }  // namespace Scene
}  // namespace Game
