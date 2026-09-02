//インクルード=================================================
#include "FreeRunScene.h"

#include <array>
#include <string>

#include "SceneFactory.h"
#include "SceneTypes.h"
#include "engine/game/component/Camera.h"
#include "engine/game/component/Renderer.h"
#include "engine/game/component/Suspension.h"
#include "engine/game/component/Transform.h"
#include "engine/game/object/Box.h"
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
namespace DSMath          = DirectX::SimpleMath;

namespace Game
{
    namespace Scene
    {
        namespace
        {
            bool g_isDefaultCamera = false;

            // Groundの上面はY=1。Boxの下半分をGroundへ埋め、上半分だけ見える高さにする。
            constexpr float BOX_POSITION_Y = -0.5f;
            const DSMath::Vector3 BOX_SIZE(8.0f, 4.0f, 8.0f);

            // 車の初期進行方向（+Z）に向かって高くなるジャンプ台。
            // 低い側の上面がGroundの上面（Y=1）に接続する高さにする。
            const DSMath::Vector3 JUMP_RAMP_SIZE(12.0f, 1.0f, 20.0f);
            const DSMath::Vector3 JUMP_RAMP_POSITION(60.0f, 3.95f, 60.0f);
            const DSMath::Vector3 JUMP_RAMP_ROTATION(-20.0f, 0.0f, 0.0f);

            // 車の初期位置を避け、20ユニット間隔の4・5・4個で格子状に配置する。
            const std::array<DSMath::Vector3, 13> BOX_POSITIONS = {
                DSMath::Vector3(-30.0f, BOX_POSITION_Y, 50.0f),
                DSMath::Vector3(-10.0f, BOX_POSITION_Y, 50.0f),
                DSMath::Vector3(10.0f, BOX_POSITION_Y, 50.0f),
                DSMath::Vector3(30.0f, BOX_POSITION_Y, 50.0f),

                DSMath::Vector3(-40.0f, BOX_POSITION_Y, 70.0f),
                DSMath::Vector3(-20.0f, BOX_POSITION_Y, 70.0f),
                DSMath::Vector3(0.0f, BOX_POSITION_Y, 70.0f),
                DSMath::Vector3(20.0f, BOX_POSITION_Y, 70.0f),
                DSMath::Vector3(40.0f, BOX_POSITION_Y, 70.0f),

                DSMath::Vector3(-30.0f, BOX_POSITION_Y, 90.0f),
                DSMath::Vector3(-10.0f, BOX_POSITION_Y, 90.0f),
                DSMath::Vector3(10.0f, BOX_POSITION_Y, 90.0f),
                DSMath::Vector3(30.0f, BOX_POSITION_Y, 90.0f),
            };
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

            {
                auto jumpRamp =
                    m_container.AddGameObject<Object::Box>("JumpRamp", Core::Layer::WORLD_OBJECT);
                if (jumpRamp)
                {
                    jumpRamp->SetSize(JUMP_RAMP_SIZE);
                    jumpRamp->SetPosition(JUMP_RAMP_POSITION);
                    jumpRamp->SetRotation(JUMP_RAMP_ROTATION);
                    jumpRamp->Initialize();
                    jumpRamp->Activation();
                }
            }

            for (std::size_t i = 0; i < BOX_POSITIONS.size(); ++i)
            {
                auto box = m_container.AddGameObject<Object::Box>(
                    "Box_" + std::to_string(i + 1),
                    Core::Layer::WORLD_OBJECT);
                if (!box)
                {
                    continue;
                }

                box->SetSize(BOX_SIZE);
                box->SetPosition(BOX_POSITIONS[i]);
                box->Initialize();
                box->Activation();
            }

            auto car = m_container.AddGameObject<Object::Car>("ball", Core::Layer::WORLD_OBJECT);
            car->Initialize();
            car->Activation();
            car->SetState(0);

            // 調整対象だけをSuspensionUIへ渡し、UI処理と保存処理はGameObject側へ任せる。
            const auto suspension = car->FindComponent<Component::Suspension>();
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
                    mainCam->SetTarget(car->GetTransform());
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
            if (m_pSuspensionUI && m_pSuspensionUI->ConsumeReturnToTitleRequest())
            {
                API::Scene().ChangeScene(TITLE_SCENE, {LOAD_SCENE});
                return;
            }

            if (API::Input().IsKeyTrigger(VK_RETURN))
            {
                API::Scene().ChangeScene(TITLE_SCENE, {LOAD_SCENE});
            }

            if (API::Input().IsKeyTrigger(VK_L))
            {
                g_isDefaultCamera = !g_isDefaultCamera;
            }
        }

        /// <summary>
        /// フリー走行シーンの3DオブジェクトとスプライトUIを描画する
        /// </summary>
        void FreeRunScene::Draw()
        {
            const ObjectArrays& objects = m_container.GetLayerArrays();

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

                    if (!m_cameras["car"]->Intersects(renderer->GetBounds()))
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

                if (!m_cameras["ui"]->Intersects(renderer->GetBounds()))
                {
                    continue;
                }

                renderer->Draw();
            }
        }
    }  // namespace Scene
}  // namespace Game
