//インクルード=================================================
#include "FreeRunScene.h"

#include <array>
#include <string>

#include "SceneTypes.h"
#include "engine/game/component/DesertRenderer.h"
#include "engine/game/component/Rigidbody.h"
#include "engine/game/component/SandDustRenderer.h"
#include "engine/game/component/Suspension.h"
#include "engine/game/component/TireTrackEmitter.h"
#include "engine/game/component/Transform.h"
#include "engine/game/object/Car.h"
#include "engine/game/object/GameObjectContainer.h"
#include "engine/game/object/Ground.h"
#include "engine/game/object/MainCamera.h"
#include "engine/game/object/SkyBox.h"
#include "engine/game/object/SpeedMeter.h"
#include "engine/game/object/SunLight.h"
#include "engine/game/object/SuspensionTuningPanel.h"
#include "engine/game/object/UICamera.h"
#include "engine/system/scene/SceneFactory.h"

// API
#include "engine/api/AudioManagerAPI.h"
#include "engine/api/InputManagerAPI.h"
#include "engine/api/SceneManagerAPI.h"

// シーンをファクトリーに登録
REGISTER_SCENE(Game::Scene::FreeRunScene);

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Scene
    {
        /// <summary>
        /// シーンの名前を初期化
        /// </summary>
        FreeRunScene::FreeRunScene() :
            GameScene(FREE_RUN_SCENE)
        {}

        /// <summary>
        /// フリー走行に必要なコース、車、サスペンション調整UIを初期化する
        /// </summary>
        void FreeRunScene::OnInitialize()
        {
            API::Audio().StopAll();

            auto sky = m_container.AddGameObject<Object::SkyBox>("SkyBox", Core::Layer::BACKGROUND, this);

            if (sky)
            {
                (void)sky->SetPanoramaTexture("assets/texture/sky_box3.jpg");
            }

            {
                (void)m_container.AddGameObject<Object::SunLight>("SunLight", Core::Layer::WORLD_OBJECT, this);
            }

            auto ground = m_container.AddGameObject<Object::Ground>("ground", Core::Layer::WORLD_OBJECT, this);
            auto car = m_container.AddGameObject<Object::Car>("Car", Core::Layer::WORLD_OBJECT, this);
            if (ground && car)
            {
                // 車輪の接地結果がそろった後に、それぞれの走行演出を固定更新する。
                if (auto surface = ground->FindComponent<Component::DesertRenderer>())
                {
                    if (auto tracks = car->AddComponent<Component::TireTrackEmitter>(surface))
                    {
                        tracks->SetOwnerCar(car);
                    }
                }

                if (auto groundBody = ground->FindComponent<Component::Rigidbody>())
                {
                    if (auto dust = car->AddComponent<Component::SandDustRenderer>(groundBody))
                    {
                        dust->SetOwnerCar(car);
                        dust->BeginInitialFall();
                    }
                }
            }

            auto speedMeter = m_container.AddGameObject<Object::SpeedMeter>("SpeedMeter", Core::Layer::UI, this);
            if (speedMeter)
            {
                speedMeter->SetTarget(car);
            }

            auto panel = m_container.AddGameObject<Object::SuspensionTuningPanel>("SuspensionTuningPanel", Core::Layer::UI, this);
            if (panel)
            {
                panel->SetTarget(car);
            }

            {
                my::observer_ptr<Object::MainCamera> mainCam = m_container.AddGameObject<Object::MainCamera>("MainCamera", Core::Layer::SYSTEM, this);
                if (mainCam)
                {
                    mainCam->SetTarget(car->GetTransform());
                }

                (void)m_container.AddGameObject<Object::UICamera>("UICamera", Core::Layer::SYSTEM, this);
            }
        }

        /// <summary>
        /// シーン遷移を処理する
        /// </summary>
        void FreeRunScene::OnUpdate()
        {
            if (API::Input().IsKeyTrigger(VK_RETURN) || API::Input().IsButtonTrigger(XINPUT_A))
            {
                auto panel = Object::GameObject::FindByName<Object::GameObject>("SuspensionTuningPanel");
                if (panel)
                {
                    panel->Deactivation();
                }

                API::Scene().LoadAndChangeScene(TITLE_SCENE, {LOAD_SCENE});
            }
        }
    }  // namespace Scene
}  // namespace Game
