//インクルード=================================================
#include "TitleScene.h"

#include "SceneTypes.h"
#include "engine/game/component/PerspectiveCamera.h"
#include "engine/game/component/Rigidbody.h"
#include "engine/game/component/SandDustRenderer.h"
#include "engine/game/component/Transform.h"
#include "engine/game/object/GameObjectContainer.h"
#include "engine/game/object/Ground.h"
#include "engine/game/object/LoadSceneObject.h"
#include "engine/game/object/SkyBox.h"
#include "engine/game/object/StaticCar.h"
#include "engine/game/object/SunLight.h"
#include "engine/game/object/TitleCamera.h"
#include "engine/game/object/UICamera.h"
#include "engine/game/object/UIObject.h"
#include "engine/system/scene/SceneFactory.h"

// API
#include "engine/api/AudioManagerAPI.h"
#include "engine/api/InputManagerAPI.h"
#include "engine/api/SceneManagerAPI.h"
#include "engine/api/TimerAPI.h"

// シーンをファクトリーに登録
REGISTER_SCENE(Game::Scene::TitleScene);

namespace Math = DirectX::SimpleMath;

namespace Game
{
    namespace Scene
    {
        namespace
        {
            constexpr float CAM_POS_X = 1.43f;
            constexpr float CAM_POS_Y = 3.15f;
            constexpr float CAM_POS_Z = 8.63f;

            constexpr float CAM_LOOKAT_X = 0.91f;
            constexpr float CAM_LOOKAT_Y = 3.22f;
            constexpr float CAM_LOOKAT_Z = 7.79f;
        }  // namespace

        /// <summary>
        /// シーンの名前を初期化
        /// </summary>
        TitleScene::TitleScene() :
            GameScene(TITLE_SCENE),
            m_logoPosY(500.0f),
            m_isLogoMoving(false),
            m_logoMoveCount(0.0f)
        {}

        /// <summary>
        /// タイトルシーンの初期化
        /// </summary>
        void TitleScene::OnInitialize()
        {
            API::Audio().StopAll();

            auto sky = m_container.AddGameObject<Object::SkyBox>("SkyBox", Core::Layer::BACKGROUND, this);

            if (sky)
            {
                (void)sky->SetPanoramaTexture("assets/texture/sky_box3.jpg");
            }

            auto car = m_container.AddGameObject<Object::StaticCar>("Car", Core::Layer::WORLD_OBJECT, this);

            {
                auto cam = m_container.AddGameObject<Object::TitleCamera>("MainCamera", Core::Layer::SYSTEM, this);
                (void)m_container.AddGameObject<Object::UICamera>("UICamera", Core::Layer::SYSTEM, this);
                (void)m_container.AddGameObject<Object::SunLight>("SunLight", Core::Layer::WORLD_OBJECT, this);

                cam->SetTarget(car->GetTransform());
                /*cam->GetTransform()->SetPosition(CAM_POS_X, CAM_POS_Y, CAM_POS_Z);
                cam->FindComponent<Component::PerspectiveCamera>()->SetLookAt({CAM_LOOKAT_X, CAM_LOOKAT_Y, CAM_LOOKAT_Z});*/
            }

            {
                m_logo = m_container.AddGameObject<Object::UIObject>("text1", Core::Layer::UI, this);
                m_logo->SetTexture("assets/texture/titletext.png");
                auto tf = m_logo->GetTransform();
                //tf->SetPosition(0.0f, 150.0f, 0.0f);
                tf->SetPosition(0.0f, 500.0f, 0.0f);
                tf->SetScale(800.0f, 200.0f, 0.0f);
            }

            auto ground = m_container.AddGameObject<Object::Ground>("ground", Core::Layer::WORLD_OBJECT, this);
            if (ground && car)
            {
                if (auto groundBody = ground->FindComponent<Component::Rigidbody>())
                {
                    if (auto dust = car->AddComponent<Component::SandDustRenderer>(groundBody))
                    {
                        dust->SetOwnerCar(car);
                        dust->BeginInitialFall();
                    }
                }
            }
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
            m_logoMoveCount += API::Timer().GetDeltaTime();
            if (m_logoMoveCount >= 2.0f)
            {
                m_isLogoMoving = true;
            }

            if (m_isLogoMoving)
            {
                m_logoPosY = std::max(150.0f, m_logoPosY - 500.0f * API::Timer().GetDeltaTime());
                auto tf    = m_logo->GetTransform();
                tf->SetPosition(0.0f, m_logoPosY, 0.0f);
            }

            if (API::Input().IsKeyTrigger(VK_RETURN) || API::Input().IsButtonTrigger(XINPUT_A))
            {
                API::Scene().LoadAndChangeScene(FREE_RUN_SCENE, {LOAD_SCENE});
            }
        }
    }  // namespace Scene
}  // namespace Game
