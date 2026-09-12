//インクルード=================================================
#include <sstream>

#include "GameScene.h"
#include "SceneFactory.h"
#include "SceneTypes.h"
#include "engine/System/Debug/DebugUI.h"
#include "engine/game/component/Camera.h"
#include "engine/game/component/Renderer.h"
#include "engine/game/component/Suspension.h"
#include "engine/game/component/Transform.h"
#include "engine/game/data/SuspensionSettingsIO.h"
#include "engine/game/object/BackGround.h"
#include "engine/game/object/Car.h"
#include "engine/game/object/GameObjectContainer.h"
#include "engine/game/object/Ground.h"
#include "engine/game/object/MainCamera.h"
#include "engine/game/object/Pole.h"
#include "engine/game/object/SunLight.h"
#include "engine/game/object/UICamera.h"
#include "engine/game/object/UIObject.h"

// API
#include "engine/api/AudioManagerAPI.h"
#include "engine/api/InputManagerAPI.h"
#include "engine/api/SceneManagerAPI.h"
#include "engine/api/TimerAPI.h"

// シーンをファクトリーに登録
REGISTER_SCENE(Game::Scene::GameScene);

using GameObjectContainer = Game::Object::GameObjectContainer;
using ObjectArrays        = GameObjectContainer::ObjectArrays;
namespace Math            = DirectX::SimpleMath;

namespace Game
{
    namespace Scene
    {
        namespace
        {
            bool g_isDefaultCamera = false;
        }

        /// <summary>
        /// シーンの名前を初期化
        /// </summary>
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
                auto lightObj = m_container.AddGameObject<Object::SunLight>("SunLight", Core::Layer::WORLD_OBJECT);
                if (lightObj)
                {
                    lightObj->Initialize();
                    lightObj->Activation();
                }
            }

            {
                auto uiBack = m_container.AddGameObject<Object::UIObject>("uiback", Core::Layer::UI);
                uiBack->Initialize();
                uiBack->Activation();
                uiBack->SetTexture("assets/texture/ui_back.png");
                auto tf = uiBack->GetTransform();
                tf->SetPosition(-475.0f, -300.0f, 0.0f);
                tf->SetScale(270.0f, 75.0f, 0.0f);
            }

            {
                auto number = m_container.AddGameObject<Object::UIObject>("number_1", Core::Layer::UI);
                number->Initialize();
                number->Activation();
                number->SetTexture("assets/texture/number.png");
                auto tf = number->GetTransform();
                tf->SetPosition(-425.0f, -300.0f, 0.0f);
                tf->SetScale(95.0f, 72.0f, 0.0f);
                number->DivideSprite(10, 1);
                number->SetFrame(1);
            }

            {
                auto number = m_container.AddGameObject<Object::UIObject>("number_10", Core::Layer::UI);
                number->Initialize();
                number->Activation();
                number->SetTexture("assets/texture/number.png");
                auto tf = number->GetTransform();
                tf->SetPosition(-520.0f, -300.0f, 0.0f);
                tf->SetScale(95.0f, 72.0f, 0.0f);
                number->DivideSprite(10, 1);
                number->SetFrame(0);
            }

            {
                auto number = m_container.AddGameObject<Object::UIObject>("poletext", Core::Layer::UI);
                number->Initialize();
                number->Activation();
                number->SetTexture("assets/texture/poletext.png");
                auto tf = number->GetTransform();
                tf->SetPosition(-472.5f, -200.0f, 0.0f);
                tf->SetScale(200.0f, 170.0f, 0.0f);
                number->DivideSprite(1, 1);
                number->SetFrame(0);
            }

            {
                auto ground = m_container.AddGameObject<Object::Ground>("ground", Core::Layer::WORLD_OBJECT);
                ground->Initialize();
                ground->Activation();
            }

            auto ball = m_container.AddGameObject<Object::Car>("ball", Core::Layer::WORLD_OBJECT);
            ball->Initialize();
            if (const auto suspension = ball->FindComponent<Component::Suspension>())
            {
                const Data::SuspensionSettingsLoadResult result = Data::SuspensionSettingsIO::Load();
                const Data::SuspensionPresetCollection& presets = result.collection;
                suspension->ApplyTuningProfile(presets.presets[presets.activePresetIndex].profile);
            }
            ball->Activation();
            ball->SetCollectedPoleCount(0);

            {
                // MainCamera
                my::observer_ptr<Object::MainCamera> mainCam =
                    m_container.AddGameObject<Object::MainCamera>("MainCamera", Core::Layer::SYSTEM);
                if (mainCam)
                {
                    mainCam->Initialize();
                    mainCam->Activation();
                    mainCam->SetTarget(ball->GetTransform());  // カメラのターゲットを車に設定
                    m_cameras["car"] = mainCam->FindComponent<Component::Camera>();
                }

                // UICamera
                my::observer_ptr<Object::UICamera> uiCam =
                    m_container.AddGameObject<Object::UICamera>("UICamera", Core::Layer::SYSTEM);
                if (uiCam)
                {
                    uiCam->Initialize();
                    uiCam->Activation();
                    m_cameras["ui"] = uiCam->FindComponent<Component::Camera>();
                }
            }

            /*{
                for (int i = 0; i < clearCnt; i++)
                {
                    std::ostringstream oss;
                    oss << "pole_" << i + 1;
                    std::string pole = oss.str();

                    auto polePtr = m_container.AddGameObject<Object::Pole>(pole);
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
            time += API::Timer().GetDeltaTime();

            auto ball = Object::GameObject::FindByName<Object::Car>("ball");

            my::observer_ptr<Object::UIObject> count[2] = {};
            count[0]                                    = Object::GameObject::FindByName<Object::UIObject>("number_1");
            count[1]                                    = Object::GameObject::FindByName<Object::UIObject>("number_10");

            if (!ball)
            {
                return;
            }

            poleCount = ball->GetCollectedPoleCount();
            for (int i = 0; i < 2; i++)
            {
                int cnt = poleCount % (int)pow(10, i + 1) / (int)pow(10, i);
                count[i]->SetFrame(cnt);
            }

            if (ball->GetCollectedPoleCount() >= clearCnt)
            {
                //API::Scene().ChangeScene<ResultScene>();
            }

            if (API::Input().IsKeyTrigger(VK_RETURN))
            {
                API::Scene().ChangeScene(RESULT_SCENE, {LOAD_SCENE});
                //API::Scene().AddScene(LOAD_SCENE);
            }

            if (API::Input().IsKeyTrigger(VK_L))
            {
                g_isDefaultCamera = !g_isDefaultCamera;
            }
        }

        /// <summary>
        /// ゲームシーンの描画処理
        /// </summary>
        void GameScene::Draw()
        {
            // コンテナからゲームオブジェクトを取得
            const ObjectArrays& objects = m_container.GetLayerArrays();

            if (g_isDefaultCamera)
            {
                // デフォルトカメラを使う場合は、カメラをセット
                m_cameras["default"]->Adapt();
            }
            else
            {
                // デフォルトカメラを使わない場合は、MainCameraをセット
                m_cameras["car"]->Adapt();
            }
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
                            if (!m_cameras["car"]->Intersects(renderer->GetBounds()))
                            {
                                continue;  // 描画範囲外なら描画をスキップ
                            }

                            renderer->Draw();
                        }
                    }
                }
            }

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
    }  // namespace Scene
}  // namespace Game
