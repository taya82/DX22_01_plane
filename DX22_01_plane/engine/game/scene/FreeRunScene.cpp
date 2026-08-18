//インクルード=================================================
#include "FreeRunScene.h"

#include <sstream>

#include "SceneFactory.h"
#include "SceneTypes.h"
#include "engine/System/Debug/DebugUI.h"
#include "engine/game/component/Camera.h"
#include "engine/game/component/Renderer.h"
#include "engine/game/component/Transform.h"
#include "engine/game/object/Car.h"
#include "engine/game/object/GameObjectContainer.h"
#include "engine/game/object/Ground.h"
#include "engine/game/object/MainCamera.h"
#include "engine/game/object/SunLight.h"
#include "engine/game/object/UICamera.h"

// API
#include "engine/api/AudioManagerAPI.h"
#include "engine/api/InputManagerAPI.h"
#include "engine/api/SceneManagerAPI.h"
#include "engine/api/TimerAPI.h"

// シーンをファクトリーに登録
REGISTER_SCENE(Game::Scene::FreeRunScene);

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
        namespace
        {
            bool g_isDefaultCamera = false;
        }

        FreeRunScene::FreeRunScene() :
            BaseScene(GAME_SCENE)
        {}

        /// <summary>
        /// ゲームシーンの初期化
        /// </summary>
        void FreeRunScene::OnInitialize()
        {
            API::Audio().StopAll();

            {
                auto lightObj = m_container.AddGameObject<Object::SunLight>("SunLight", Core::Layer::WORLD_OBJECT);
                if (lightObj)
                {
                    lightObj->Initialize();
                    lightObj->Activation();
                }
            }

            {
                auto ground = m_container.AddGameObject<Object::Ground>("ground", Core::Layer::WORLD_OBJECT);
                ground->Initialize();
                ground->Activation();
            }

            auto ball = m_container.AddGameObject<Object::Car>("ball", Core::Layer::WORLD_OBJECT);
            ball->Initialize();
            ball->Activation();
            ball->SetState(0);

            {
                // MainCamera
                my::observer_ptr<Object::MainCamera> mainCam =
                    m_container.AddGameObject<Object::MainCamera>("MainCamera", Core::Layer::SYSTEM);
                if (mainCam)
                {
                    mainCam->Initialize();
                    mainCam->Activation();
                    mainCam->SetTarget(ball->transform());  // カメラのターゲットを車に設定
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
        }

        /// <summary>
        /// ゲームシーンの終了処理
        /// </summary>
        void FreeRunScene::OnFinalize() {}

        /// <summary>
        /// ゲームシーンの更新処理
        /// </summary>
        void FreeRunScene::OnUpdate()
        {
            if (API::Input().GetKeyTrigger(VK_RETURN))
            {
                API::Scene().ChangeScene(TITLE_SCENE, {LOAD_SCENE});
            }

            if (API::Input().GetKeyTrigger(VK_L))
            {
                g_isDefaultCamera = !g_isDefaultCamera;
            }
        }

        /// <summary>
        /// ゲームシーンの描画処理
        /// </summary>
        void FreeRunScene::Draw()
        {
            // コンテナからゲームオブジェクトを取得
            const ObjectArrays& objects = m_container.layerArrays();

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