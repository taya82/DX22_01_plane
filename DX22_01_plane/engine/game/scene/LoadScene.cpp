//インクルード=================================================
#include "LoadScene.h"

#include <utility>

#include "engine/AssetLoader.h"
#include "engine/ShaderType.h"
#include "engine/game/object/GameObjectContainer.h"
#include "engine/game/object/LoadSceneObject.h"
#include "engine/game/object/UICamera.h"
#include "engine/system/scene/SceneFactory.h"

// API
#include "engine/api/SceneManagerAPI.h"

// シーンをファクトリーに登録
REGISTER_SCENE(Game::Scene::LoadScene);

namespace Game
{
    namespace Scene
    {
        namespace
        {
            Object::UIObject::SpriteShaders spriteShaders;
        }  // namespace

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
            using Graphics::Assets::ShaderType;

            // フェードの進行を遷移先のロード状態に合わせる。
            m_container.AddGameObject<Object::UICamera>("UICamera", Core::Layer::SYSTEM, this);
            m_loadHandle = API::Scene().GetTransitionLoadHandle();

            // ロード画面は OnLoadAsync を経由しないため、描画用アセットをここで読み込む。
            spriteShaders.vertex = Graphics::Assets::LoadShader(ShaderType::Vertex, "assets/shader/vs/VS_UnlitTexture.hlsl");
            spriteShaders.pixel  = Graphics::Assets::LoadShader(ShaderType::Pixel, "assets/shader/ps/PS_UnlitTexture.hlsl");

            m_loadingUI = m_container.AddGameObject<Object::LoadSceneObject>(
                "loadscene", Core::Layer::UI, this, std::move(spriteShaders));
            if (!m_loadingUI)
            {
                return;
            }

            m_loadingUI->SetTextures({
                .background = Graphics::Assets::LoadTexture("Assets/Texture/whitebg.png"),
                .ground     = Graphics::Assets::LoadTexture("Assets/Sprite/LoadingGround.png"),
                .pebbles    = Graphics::Assets::LoadTexture("Assets/Sprite/LoadingPebbles.png"),
                .dust       = Graphics::Assets::LoadTexture("Assets/Sprite/LoadingDust.png"),
                .car        = Graphics::Assets::LoadTexture("Assets/Sprite/LoadingCar.png"),
                .travelText = Graphics::Assets::LoadTexture("Assets/Sprite/LoadingTravelText.png")
            });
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
