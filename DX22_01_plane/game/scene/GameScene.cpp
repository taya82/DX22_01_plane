//インクルード=================================================
#include "GameScene.h"

#include <sstream>

#include "SceneFactory.h"
#include "SceneTypes.h"
#include "System/Debug/DebugUI.h"
#include "game/component/DirectionalLight.h"
#include "game/component/MainCamera.h"
#include "game/component/PointLight.h"
#include "game/component/Renderer.h"
#include "game/component/Transform.h"
#include "game/component/UICamera.h"
#include "game/object/BackGround.h"
#include "game/object/GameObjectContainer.h"
#include "game/object/GolfBall.h"
#include "game/object/Ground.h"
#include "game/object/Pole.h"
#include "game/object/UIObject.h"

// API
#include "api/AudioManagerAPI.h"
#include "api/InputManagerAPI.h"
#include "api/SceneManagerAPI.h"
#include "api/TimerAPI.h"

// シーンをファクトリーに登録
REGISTER_SCENE(Game::Scene::GameScene);

using GameObject          = Game::Object::GameObject;
using GameObjectContainer = Game::Object::GameObjectContainer;
using ObjectArrays        = GameObjectContainer::ObjectArrays;
namespace Math            = DirectX::SimpleMath;

namespace Game
{
    /// <summary>
    /// シーンの名前を初期化
    /// </summary>
    namespace Scene
    {
        GameScene::GameScene() :
            BaseScene(GAME_SCENE)
        {}

        /// <summary>
        /// ゲームシーンの初期化
        /// </summary>
        void GameScene::OnInitialize()
        {
            API::Audio().StopAll();

            time = 0;

            {
                my::observer_ptr<GameObject> lightObj = m_container.AddGameObject<GameObject>("SunLight", Core::Layer::WORLD_OBJECT);
                if (lightObj)
                {
                    lightObj->Initialize();
                    lightObj->Activation();
                    lightObj->AddComponent<Component::DirectionalLight>();
                }
            }

            {
                auto uiBack = m_container.AddGameObject<Game::Object::UIObject>("uiback", Core::Layer::UI);
                uiBack->Initialize();
                uiBack->Activation();
                uiBack->SetTexture("assets/texture/ui_back.png");
                auto tf = uiBack->transform();
                tf->SetPosition(-475.0f, -300.0f, 0.0f);
                tf->SetScale(270.0f, 75.0f, 0.0f);
            }

            {
                auto number = m_container.AddGameObject<Game::Object::UIObject>("number_1", Core::Layer::UI);
                number->Initialize();
                number->Activation();
                number->SetTexture("assets/texture/number.png");
                auto tf = number->transform();
                tf->SetPosition(-425.0f, -300.0f, 0.0f);
                tf->SetScale(95.0f, 72.0f, 0.0f);
                number->DivideSprite(10, 1);
                number->SetFrame(1);
            }

            {
                auto number = m_container.AddGameObject<Game::Object::UIObject>("number_10", Core::Layer::UI);
                number->Initialize();
                number->Activation();
                number->SetTexture("assets/texture/number.png");
                auto tf = number->transform();
                tf->SetPosition(-520.0f, -300.0f, 0.0f);
                tf->SetScale(95.0f, 72.0f, 0.0f);
                number->DivideSprite(10, 1);
                number->SetFrame(0);
            }

            {
                auto number = m_container.AddGameObject<Game::Object::UIObject>("poletext", Core::Layer::UI);
                number->Initialize();
                number->Activation();
                number->SetTexture("assets/texture/poletext.png");
                auto tf = number->transform();
                tf->SetPosition(-472.5f, -200.0f, 0.0f);
                tf->SetScale(200.0f, 170.0f, 0.0f);
                number->DivideSprite(1, 1);
                number->SetFrame(0);
            }

            {
                auto ground = m_container.AddGameObject<Game::Object::Ground>("ground", Core::Layer::WORLD_OBJECT);
                ground->Initialize();
                ground->Activation();
            }

            auto ball = m_container.AddGameObject<Game::Object::GolfBall>("ball", Core::Layer::WORLD_OBJECT);
            ball->Initialize();
            ball->Activation();
            ball->SetState(0);

            // カメラ用 GameObject を生成してコンポーネントを追加
            {
                // MainCamera
                my::observer_ptr<GameObject> mainCam =
                    m_container.AddGameObject<GameObject>("MainCamera", Core::Layer::SYSTEM);
                if (mainCam)
                {
                    mainCam->Initialize();
                    mainCam->Activation();
                    auto mainCameraComp = mainCam->AddComponent<Component::MainCamera>();
                    mainCameraComp->SetTarget(ball->transform());  // カメラのターゲットを車に設定
                    m_cameras["car"] = mainCameraComp;
                }

                // UICamera
                my::observer_ptr<GameObject> uiCam =
                    m_container.AddGameObject<GameObject>("UICamera", Core::Layer::SYSTEM);
                if (uiCam)
                {
                    uiCam->Initialize();
                    uiCam->Activation();
                    m_cameras["ui"] = uiCam->AddComponent<Component::UICamera>();
                }
            }

            /*{
                for (int i = 0; i < clearCnt; i++)
                {
                    std::ostringstream oss;
                    oss << "pole_" << i + 1;
                    std::string pole = oss.str();

                    auto polePtr = m_container.AddGameObject<Game::Object::Pole>(pole);
                    polePtr->Initialize();
                }
            }*/

            //API::Audio().Play("GameSceneBGM");
        }

        /// <summary>
        /// ゲームシーンの終了処理
        /// </summary>
        void GameScene::OnFinalize() {}

        /// <summary>
        /// ゲームシーンの更新処理
        /// </summary>
        void GameScene::OnUpdate()
        {
            time += API::Timer().deltaTime();

            auto ball = m_container.FindGameObjectByName<Game::Object::GolfBall>("ball");

            my::observer_ptr<Game::Object::UIObject> count[2] = {};
            count[0] = m_container.FindGameObjectByName<Game::Object::UIObject>("number_1");
            count[1] = m_container.FindGameObjectByName<Game::Object::UIObject>("number_10");

            if (!ball)
            {
                return;
            }

            poleCount = ball->GetState();
            for (int i = 0; i < 2; i++)
            {
                int cnt = poleCount % (int)pow(10, i + 1) / (int)pow(10, i);
                count[i]->SetFrame(cnt);
            }

            if (ball->GetState() >= clearCnt)
            {
                //API::Scene().ChangeScene<ResultScene>();
            }

            if (API::Input().GetKeyTrigger(VK_RETURN))
            {
                API::Scene().ChangeScene(RESULT_SCENE, {LOAD_SCENE});
                //API::Scene().AddScene(LOAD_SCENE);
            }
        }

        /// <summary>
        /// ゲームシーンの描画処理
        /// </summary>
        void GameScene::Draw()
        {
            // コンテナからゲームオブジェクトを取得
            const ObjectArrays& objects = m_container.layerArrays();

            // カメラをセット
            m_cameras["car"]->BeginScene();

            // 通常オブジェクトの描画
            for (size_t i = 0; i < GameObjectContainer::LAYER_COUNT; ++i)
            {
                if (i == static_cast<size_t>(Core::Layer::UI))
                {
                    continue;  // UIはスキップ
                }

                for (const auto& obj : objects[i])
                {
                    if (obj)
                    {
                        my::observer_ptr renderer = obj->FindComponent<Component::Renderer>();

                        // 描画コンポーネントを持っていてアクティブなものだけ描画する
                        if (renderer && renderer->IsActive())
                        {
                            // 描画範囲との当たり判定
                            if (!m_cameras["car"]->Intersects(renderer->bounds()))
                            {
                                continue;  // 描画範囲外なら描画をスキップ
                            }

                            renderer->Draw();
                        }
                    }
                }
            }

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