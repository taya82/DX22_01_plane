//インクルード=================================================
#include "LoadScene.h"

#include "SceneFactory.h"
#include "SceneTypes.h"
#include "engine/System/Debug/DebugUI.h"
#include "engine/game/component/OrthographicCamera.h"
#include "engine/game/component/Renderer.h"
#include "engine/game/object/GameObjectContainer.h"
#include "engine/game/object/LoadSceneObject.h"
#include "engine/game/object/UICamera.h"

// API
#include "engine/api/AudioManagerAPI.h"
#include "engine/api/InputManagerAPI.h"
#include "engine/api/SceneManagerAPI.h"

// シーンをファクトリーに登録
REGISTER_SCENE(Game::Scene::LoadScene);

using GameObjectContainer = Game::Object::GameObjectContainer;
using ObjectArrays        = GameObjectContainer::ObjectArrays;

namespace Game
{
    namespace Scene
    {
        /// <summary>
        /// シーンの名前を初期化
        /// </summary>
        LoadScene::LoadScene() :
            BaseScene("LoadScene")
        {}

        /// <summary>
        /// ロードシーンの初期化
        /// </summary>
        void LoadScene::OnInitialize()
        {
            {
                // UICamera
                my::observer_ptr<Object::UICamera> uiCam =
                    m_container.AddGameObject<Object::UICamera>("UICamera", Core::Layer::SYSTEM);
                if (uiCam)
                {
                    uiCam->Initialize();
                    uiCam->Activation();
                    m_cameras["ui"] = uiCam->FindComponent<Component::OrthographicCamera>();
                }
            }

            auto load = m_container.AddGameObject<Object::LoadSceneObject>("loadscene", Core::Layer::UI);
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

        /// <summary>
        /// ロードシーンの描画処理
        /// </summary>
        void LoadScene::Draw()
        {
            // コンテナからゲームオブジェクトを取得
            const ObjectArrays& objects = m_container.layerArrays();

            // カメラをセット
            m_cameras["ui"]->BeginScene();

            // UIオブジェクトの描画
            for (const auto& obj : objects[static_cast<size_t>(Core::Layer::UI)])
            {
                if (obj)
                {
                    my::observer_ptr renderer = obj->FindComponent<Component::Renderer>();

                    // 描画コンポーネントを持っていてアクティブなものだけ描画する
                    if (renderer && renderer->IsActive())
                    {
                        // 描画範囲との当たり判定
                        if (!m_cameras["ui"]->Intersects(renderer->bounds()))
                        {
                            continue;  // 描画範囲外の外なら描画をスキップ
                        }

                        renderer->Draw();
                    }
                }
            }
        }
    }  // namespace Scene
}  // namespace Game