//インクルード=================================================
#include "FreeRunScene.h"

#include "SceneFactory.h"
#include "SceneTypes.h"
#include "engine/game/component/Camera.h"
#include "engine/game/component/Renderer.h"
#include "engine/game/component/SuspensionComponent.h"
#include "engine/game/component/Transform.h"
#include "engine/game/object/Car.h"
#include "engine/game/object/GameObjectContainer.h"
#include "engine/game/object/Ground.h"
#include "engine/game/object/MainCamera.h"
#include "engine/game/object/SunLight.h"
#include "engine/game/object/SuspensionUI.h"
#include "engine/game/object/UICamera.h"

// API
#include "engine/api/AudioManagerAPI.h"
#include "engine/api/InputManagerAPI.h"
#include "engine/api/SceneManagerAPI.h"

// シーンをファクトリーに登録
REGISTER_SCENE(Game::Scene::FreeRunScene);

using GameObjectContainer = Game::Object::GameObjectContainer;
using ObjectArrays        = GameObjectContainer::ObjectArrays;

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
        FreeRunScene::FreeRunScene() :
            BaseScene(FREE_RUN_SCENE)
        {}

        /// <summary>
        /// フリー走行に必要なコース、車、サスペンション調整UIを初期化する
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

            auto car = m_container.AddGameObject<Object::Car>("ball", Core::Layer::WORLD_OBJECT);
            car->Initialize();
            car->Activation();
            car->SetState(0);

            // 調整対象だけをSuspensionUIへ渡し、UI処理と保存処理はGameObject側へ任せる。
            const auto suspension = car->FindComponent<Component::SuspensionComponent>();
            m_pSuspensionUI =
                m_container.AddGameObject<Object::SuspensionUI>("SuspensionUI", Core::Layer::UI, suspension);
            if (m_pSuspensionUI)
            {
                m_pSuspensionUI->Initialize();
                m_pSuspensionUI->Activation();
            }

            {
                my::observer_ptr<Object::MainCamera> mainCam =
                    m_container.AddGameObject<Object::MainCamera>("MainCamera", Core::Layer::SYSTEM);
                if (mainCam)
                {
                    mainCam->Initialize();
                    mainCam->Activation();
                    mainCam->SetTarget(car->transform());
                    m_cameras["car"] = mainCam->FindComponent<Component::Camera>();
                }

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
        /// シーンが保持しているSuspensionUIへの参照を解除する
        /// </summary>
        void FreeRunScene::OnFinalize()
        {
            m_pSuspensionUI.reset();
        }

        /// <summary>
        /// シーン遷移とカメラ切り替えを処理する
        /// </summary>
        void FreeRunScene::OnUpdate()
        {
            if (m_pSuspensionUI && m_pSuspensionUI->ConsumeStartTimeAttackRequest())
            {
                API::Scene().ChangeScene(GAME_SCENE, {LOAD_SCENE});
                return;
            }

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
        /// フリー走行シーンの3DオブジェクトとスプライトUIを描画する
        /// </summary>
        void FreeRunScene::Draw()
        {
            const ObjectArrays& objects = m_container.layerArrays();

            if (g_isDefaultCamera)
            {
                m_cameras["default"]->Adapt();
            }
            else
            {
                m_cameras["car"]->Adapt();
            }

            for (size_t i = 0; i < GameObjectContainer::LAYER_COUNT; ++i)
            {
                if (i == static_cast<size_t>(Core::Layer::UI))
                {
                    continue;
                }

                for (const auto& obj : objects[i])
                {
                    if (!obj)
                    {
                        continue;
                    }

                    my::observer_ptr renderer = obj->FindComponent<Component::Renderer>();
                    if (!renderer || !renderer->IsActive())
                    {
                        continue;
                    }

                    if (!m_cameras["car"]->Intersects(renderer->bounds()))
                    {
                        continue;
                    }

                    renderer->Draw();
                }
            }

            m_cameras["ui"]->Adapt();

            for (const auto& obj : objects[static_cast<size_t>(Core::Layer::UI)])
            {
                if (!obj)
                {
                    continue;
                }

                my::observer_ptr renderer = obj->FindComponent<Component::Renderer>();
                if (!renderer || !renderer->IsActive())
                {
                    continue;
                }

                if (!m_cameras["ui"]->Intersects(renderer->bounds()))
                {
                    continue;
                }

                renderer->Draw();
            }
        }
    }  // namespace Scene
}  // namespace Game
