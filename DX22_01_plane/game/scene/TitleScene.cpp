//インクルード=================================================
#include "TitleScene.h"

#include "SceneFactory.h"
#include "SceneTypes.h"
#include "System/Debug/DebugUI.h"
#include "game/component/DefaultCamera.h"
#include "game/component/Renderer.h"
#include "game/component/Transform.h"
#include "game/component/UICamera.h"
#include "game/object/BackGround.h"
#include "game/object/GameObjectContainer.h"
#include "game/object/UIObject.h"

// API
#include "api/AudioManagerAPI.h"
#include "api/InputManagerAPI.h"
#include "api/SceneManagerAPI.h"

// シーンをファクトリーに登録
REGISTER_SCENE(Game::Scene::TitleScene);

namespace Math            = DirectX::SimpleMath;
using GameObject          = Game::Object::GameObject;
using GameObjectContainer = Game::Object::GameObjectContainer;
using ObjectArrays        = GameObjectContainer::ObjectArrays;

namespace Game
{
    namespace Scene
    {
        /// <summary>
        /// シーンの名前を初期化
        /// </summary>
        TitleScene::TitleScene() :
            BaseScene(TITLE_SCENE)
        {}

        /// <summary>
        /// タイトルシーンの初期化
        /// </summary>
        void TitleScene::OnInitialize()
        {
            API::Audio().StopAll();

            // カメラ用 GameObject を生成してコンポーネントを追加
            {
                // UICamera
                my::observer_ptr<GameObject> uiCam = m_container.AddGameObject<GameObject>("UICamera", Core::Layer::SYSTEM);
                if (uiCam)
                {
                    uiCam->Initialize();
                    uiCam->Activation();
                    m_cameras["ui"] = uiCam->AddComponent<Component::UICamera>();
                }
            }

            auto bg01 = m_container.AddGameObject<Game::Object::BackGround>("bg01", Core::Layer::UI);
            bg01->Initialize();
            bg01->Activation();
            bg01->SetTexture("assets/texture/background1.png");

            {
                auto text = m_container.AddGameObject<Game::Object::UIObject>("text1", Core::Layer::UI);
                text->Initialize();
                text->Activation();
                text->SetTexture("assets/texture/titletext1.png");
                auto tf = text->transform();
                tf->SetPosition(0.0f, 0.0f, 0.0f);
                tf->SetScale(500.0f, 200.0f, 0.0f);
            }
            {
                auto text = m_container.AddGameObject<Game::Object::UIObject>("text2", Core::Layer::UI);
                text->Initialize();
                text->Activation();
                text->SetTexture("assets/texture/titletext2.png");
                auto tf = text->transform();
                tf->SetPosition(-300.0f, 150.0f, 0.0f);
                tf->SetScale(400.0f, 150.0f, 0.0f);
                tf->SetRotation(0.0f, 0.0f, 15.0f);
            }
            {
                auto text = m_container.AddGameObject<Game::Object::UIObject>("text3", Core::Layer::UI);
                text->Initialize();
                text->Activation();
                text->SetTexture("assets/texture/titletext3.png");
                auto tf = text->transform();
                tf->SetPosition(0.0f, -150.0f, 0.0f);
                tf->SetScale(200.0f, 70.0f, 0.0f);
            }

            /*API::Audio().Play("TitleSceneBGM");
        API::Audio().FadeOutMaster(3.0f);*/
        }

        /// <summary>
        /// タイトルシーンの終了処理
        /// </summary>
        void TitleScene::OnFinalize() {}

        /// <summary>
        /// タイトルシーンの更新処理
        /// </summary>
        void TitleScene::OnUpdate()
        {
            if (API::Input().GetKeyTrigger(VK_RETURN))
            {
                //API::Audio().FadeOutMaster(3.0f);
                API::Scene().ChangeScene(GAME_SCENE, {LOAD_SCENE});
            }
        }

        /// <summary>
        /// タイトルシーンの描画処理
        /// </summary>
        void TitleScene::Draw()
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