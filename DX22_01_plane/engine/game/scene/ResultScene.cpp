//インクルード=================================================
#include "ResultScene.h"

#include <cmath>
#include <iostream>

#include "GameScene.h"
#include "SceneTypes.h"
#include "engine/System/Debug/DebugUI.h"
#include "engine/game/component/Camera.h"
#include "engine/game/component/Renderer.h"
#include "engine/game/component/Transform.h"
#include "engine/game/object/BackGround.h"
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

using GameObjectContainer = Game::Object::GameObjectContainer;
using ObjectArrays        = GameObjectContainer::ObjectArrays;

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
                my::observer_ptr<Object::UICamera> uiCam =
                    m_container.AddGameObject<Object::UICamera>("UICamera", Core::Layer::SYSTEM, this);
                if (uiCam)
                {
                    uiCam->Initialize();
                    uiCam->Activation();
                    m_cameras["ui"] = uiCam->FindComponent<Component::Camera>();
                }
            }

            {
                auto bg01 = m_container.AddGameObject<Object::BackGround>("bg02", Core::Layer::UI, this);
                bg01->Initialize();
                bg01->Activation();
                bg01->SetTexture("assets/texture/background2.png");
            }

            {
                auto number = m_container.AddGameObject<Object::UIObject>("mNumber_1", Core::Layer::UI, this);
                number->Initialize();
                number->Activation();
                number->SetTexture("assets/texture/number.png");
                auto tf = number->GetTransform();
                tf->SetPosition(-100.0f, 0.0f, 0.0f);
                tf->SetScale(95.0f, 78.0f, 0.0f);
                number->DivideSprite(10, 1);
                number->SetFrame(1);
            }
            {
                auto number = m_container.AddGameObject<Object::UIObject>("mNumber_10", Core::Layer::UI, this);
                number->Initialize();
                number->Activation();
                number->SetTexture("assets/texture/number.png");
                auto tf = number->GetTransform();
                tf->SetPosition(-195.0f, 0.0f, 0.0f);
                tf->SetScale(95.0f, 78.0f, 0.0f);
                number->DivideSprite(10, 1);
                number->SetFrame(1);
            }

            {
                auto number = m_container.AddGameObject<Object::UIObject>("sNumber_1", Core::Layer::UI, this);
                number->Initialize();
                number->Activation();
                number->SetTexture("assets/texture/number.png");
                auto tf = number->GetTransform();
                tf->SetPosition(195.0f, 0.0f, 0.0f);
                tf->SetScale(95.0f, 78.0f, 0.0f);
                number->DivideSprite(10, 1);
                number->SetFrame(1);
            }
            {
                auto number = m_container.AddGameObject<Object::UIObject>("sNumber_10", Core::Layer::UI, this);
                number->Initialize();
                number->Activation();
                number->SetTexture("assets/texture/number.png");
                auto tf = number->GetTransform();
                tf->SetPosition(100.0f, 0.0f, 0.0f);
                tf->SetScale(95.0f, 78.0f, 0.0f);
                number->DivideSprite(10, 1);
                number->SetFrame(1);
            }

            {
                auto number = m_container.AddGameObject<Object::UIObject>("coron", Core::Layer::UI, this);
                number->Initialize();
                number->Activation();
                number->SetTexture("assets/texture/coron.png");
                auto tf = number->GetTransform();
                tf->SetPosition(0.0f, 0.0f, 0.0f);
                tf->SetScale(55.0f, 72.0f, 0.0f);
                number->DivideSprite(1, 1);
                number->SetFrame(0);
            }

            {
                auto number = m_container.AddGameObject<Object::UIObject>("time", Core::Layer::UI, this);
                number->Initialize();
                number->Activation();
                number->SetTexture("assets/texture/cleartime.png");
                auto tf = number->GetTransform();
                tf->SetPosition(0.0f, 120.0f, 0.0f);
                tf->SetScale(250.0f, 200.0f, 0.0f);
                number->DivideSprite(1, 1);
                number->SetFrame(0);
            }

            {
                auto text = m_container.AddGameObject<Object::UIObject>("text3", Core::Layer::UI, this);
                text->Initialize();
                text->Activation();
                text->SetTexture("assets/texture/titletext3.png");
                auto tf = text->GetTransform();
                tf->SetPosition(0.0f, -100.0f, 0.0f);
                tf->SetScale(200.0f, 70.0f, 0.0f);
            }

            SetScore();

            API::Audio().Play("ResultSceneBGM");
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
                API::Scene().ChangeScene(TITLE_SCENE, {LOAD_SCENE});
            }
        }

        /// <summary>
        ///　リザルトシーンの描画処理
        /// </summary>
        void ResultScene::Draw()
        {
            // コンテナからゲームオブジェクトを取得
            const ObjectArrays& objects = m_container.GetLayerArrays();
            // カメラをセット
            m_cameras["ui"]->Adapt();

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
                        if (!m_cameras["ui"]->Intersects(renderer->GetBounds()))
                        {
                            continue;  // 描画範囲外の外なら描画をスキップ
                        }

                        renderer->Draw();
                    }
                }
            }
        }

        /// <summary>
        /// スコアをUIに反映させる
        /// </summary>
        void ResultScene::SetScore()
        {
            /*int clearTime = static_cast<int>(std::floor(GameScene::GetScore()));

            std::cout << "Clear Time: " << clearTime << " seconds" << std::endl;

            int minutes = clearTime / 60;
            int seconds = clearTime % 60;

            my::observer_ptr<Object::UIObject> count[4] = {};

            count[0] = Object::GameObject::FindByName<Object::UIObject>("mNumber_1");
            count[1] = Object::GameObject::FindByName<Object::UIObject>("mNumber_10");
            count[2] = Object::GameObject::FindByName<Object::UIObject>("sNumber_1");
            count[3] = Object::GameObject::FindByName<Object::UIObject>("sNumber_10");

            for (int i = 0; i < 2; i++)
            {
                int cnt = minutes % (int)pow(10, i + 1) / (int)pow(10, i);
                count[i]->SetFrame(cnt);
            }
            for (int i = 0; i < 2; i++)
            {
                int cnt = seconds % (int)pow(10, i + 1) / (int)pow(10, i);
                count[i + 2]->SetFrame(cnt);
            }*/
        }
    }  // namespace Scene
}  // namespace Game