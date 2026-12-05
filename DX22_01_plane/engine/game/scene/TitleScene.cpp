//インクルード=================================================
#include "TitleScene.h"

#include <string>

#include "Engine/Game/Component/MeshRenderer.h"
#include "Engine/Game/Component/Rigidbody.h"
#include "Engine/Game/Component/SandDustRenderer.h"
#include "Engine/Game/Component/Transform.h"
#include "Engine/Game/Object/GameObjectContainer.h"
#include "Engine/Game/Object/Ground.h"
#include "Engine/Game/Object/SkyBox.h"
#include "Engine/Game/Object/StageSelectMenu.h"
#include "Engine/Game/Object/StaticCar.h"
#include "Engine/Game/Object/SunLight.h"
#include "Engine/Game/Object/TitleCamera.h"
#include "Engine/Game/Object/TitleLogo.h"
#include "Engine/Game/Object/UICamera.h"
#include "Engine/Graphics/Assets/AssetLoader.h"
#include "Engine/Graphics/Assets/ShaderType.h"
#include "Engine/System/Debug/Logger.h"
#include "Engine/System/Scene/SceneFactory.h"
#include "SceneTypes.h"

// API
#include "Engine/API/AudioManagerAPI.h"

// シーンをファクトリーに登録
REGISTER_SCENE(Game::Scene::TitleScene);

namespace Game
{
    namespace Scene
    {
        namespace
        {
            //Carアセット
            //3Dモデルデータ
            const std::string CAR_MODEL_PATH = "Assets/Model/Car/Tinker.fbx";
            //テクスチャディレクトリ
            const std::string CAR_MODEL_DIR = "Assets/Model/Car";

            //Groundアセット
            //3Dモデルデータ
            const std::string GROUND_MODEL_PATH = "Assets/Model/Terrain/Desert.fbx";
            //テクスチャディレクトリ
            const std::string GROUND_MODEL_DIR = "Assets/Model/Terrain";

            // スカイボックスアセット
            const std::string SKY_BOX_TEXTURE = "Assets/Texture/SkyBox.jpg";

            // 砂埃アセット
            const std::string SAND_DUST_TEXTURE = "Assets/Texture/SandDust.png";

            // シェーダーアセット
            const std::string VS_STADARD   = "Assets/Shader/VS/VS_Standard.hlsl";
            const std::string VS_UNLIT     = "Assets/Shader/VS/VS_UnlitTexture.hlsl";
            const std::string VS_SKY       = "Assets/Shader/VS/VS_SkyBox.hlsl";
            const std::string VS_SAND_DUST = "Assets/Shader/VS/VS_SandDust.hlsl";
            const std::string PS_UNLIT     = "Assets/Shader/PS/PS_UnlitTexture.hlsl";
            const std::string PS_PHONG     = "Assets/Shader/PS/PS_PhongShading.hlsl";
            const std::string PS_DESERT    = "Assets/Shader/PS/PS_Desert.hlsl";
            const std::string PS_SKY       = "Assets/Shader/PS/PS_SkyBox.hlsl";
        }  // namespace

        /// <summary>
        /// シーンの名前を初期化
        /// </summary>
        TitleScene::TitleScene() :
            GameScene(TITLE_SCENE),
            m_introStarted(false)
        {}

        /// <summary>
        /// 非同期でロードする必要のあるアセットを読み込む
        /// </summary>
        /// <returns>ロードに成功したかどうか</returns>
        bool TitleScene::OnLoadAsync()
        {
            using Graphics::Assets::ShaderType;

            const auto failed = [this](const std::string& path)
            {
                System::Debug::Logger::Warn("Failed to preload required asset in ", GetName(), ": ", path);
                return false;
            };

            if (!Graphics::Assets::LoadStaticMesh(CAR_MODEL_PATH, CAR_MODEL_DIR, true))
            {
                return failed(CAR_MODEL_PATH);
            }

            if (!Graphics::Assets::LoadStaticMesh(GROUND_MODEL_PATH, GROUND_MODEL_DIR, true))
            {
                return failed(GROUND_MODEL_PATH);
            }

            for (const auto& path : {SKY_BOX_TEXTURE, Object::TitleLogo::TITLE_TEXT, Object::TitleLogo::START_TEXT, SAND_DUST_TEXTURE})
            {
                if (!Graphics::Assets::PreloadTexture(path))
                {
                    return failed(path);
                }
            }

            for (const auto& path : Object::StageSelectMenu::MENU_SPRITES)
            {
                if (!Graphics::Assets::PreloadTexture(path))
                {
                    return failed(path);
                }
            }

            for (const auto& path : {VS_STADARD, VS_UNLIT, VS_SKY, VS_SAND_DUST})
            {
                if (!Graphics::Assets::PreloadShader(ShaderType::Vertex, path))
                {
                    return failed(path);
                }
            }

            for (const auto& path : {PS_UNLIT, PS_PHONG, PS_DESERT, PS_SKY})
            {
                if (!Graphics::Assets::PreloadShader(ShaderType::Pixel, path))
                {
                    return failed(path);
                }
            }

            return true;
        }

        /// <summary>
        /// タイトルシーンの初期化
        /// </summary>
        void TitleScene::OnInitialize()
        {
            using Graphics::Assets::ShaderType;

            API::Audio().StopAll();

            // 背景の全天球画像を設定する。
            auto sky = m_container.AddGameObject<Object::SkyBox>("SkyBox", Core::Layer::BACKGROUND, this);
            if (sky)
            {
                if (auto renderer = sky->FindComponent<Component::MeshRenderer>())
                {
                    renderer->SetMesh(Graphics::Assets::GetBoxMesh());
                    renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Vertex, VS_SKY));
                    renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Pixel, PS_SKY));
                }

                (void)sky->SetPanoramaTexture(Graphics::Assets::GetLoadedTexture(SKY_BOX_TEXTURE));
            }

            // タイトル演出用の車
            m_titleCar = m_container.AddGameObject<Object::StaticCar>("Car", Core::Layer::WORLD_OBJECT, this);
            if (m_titleCar)
            {
                m_titleCar->SetModel(Graphics::Assets::GetLoadedStaticMesh(CAR_MODEL_PATH, CAR_MODEL_DIR, true));
                if (auto renderer = m_titleCar->GetModelRenderer())
                {
                    renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Vertex, VS_STADARD));
                    renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Pixel, PS_PHONG));
                }
            }

            // タイトルカメラと照明を準備し、車を落下開始位置に配置する。
            auto cam = m_container.AddGameObject<Object::TitleCamera>("MainCamera", Core::Layer::SYSTEM, this);
            m_container.AddGameObject<Object::UICamera>("UICamera", Core::Layer::SYSTEM, this);
            m_container.AddGameObject<Object::SunLight>("SunLight", Core::Layer::WORLD_OBJECT, this);

            if (cam && m_titleCar)
            {
                auto carTransform = m_titleCar->GetTransform();
                cam->SetTarget(carTransform);

                if (auto body = m_titleCar->FindComponent<Component::Rigidbody>())
                {
                    body->SetPose({2000.0f, 30.0f, 2000.0f}, carTransform->GetRotationQuaternion());
                }
            }

            m_logo = m_container.AddGameObject<Object::TitleLogo>("TitleLogo", Core::Layer::UI, this);
            m_container.AddGameObject<Object::StageSelectMenu>("StageSelectMenu", Core::Layer::UI, this, m_logo);

            // 砂漠の地形
            auto ground = m_container.AddGameObject<Object::Ground>("ground", Core::Layer::WORLD_OBJECT, this);
            if (ground)
            {
                ground->SetModel(Graphics::Assets::GetLoadedStaticMesh(GROUND_MODEL_PATH, GROUND_MODEL_DIR, true));
                if (auto renderer = ground->GetModelRenderer())
                {
                    renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Vertex, VS_STADARD));
                    renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Pixel, PS_DESERT));
                }
            }

            // 着地時の砂埃には地面の Rigidbody と車の両方が必要。
            if (ground && m_titleCar)
            {
                if (auto groundBody = ground->FindComponent<Component::Rigidbody>())
                {
                    m_landingDust = m_titleCar->AddComponent<Component::SandDustRenderer>(groundBody);
                    if (m_landingDust)
                    {
                        m_landingDust->SetDustTexture(Graphics::Assets::GetLoadedTexture(SAND_DUST_TEXTURE));
                        m_landingDust->SetOwnerCar(m_titleCar);
                        m_landingDust->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Vertex, VS_SAND_DUST));
                        m_landingDust->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Pixel, PS_UNLIT));
                    }
                }
            }

            // 初回起動時も車体と影を表示し、ロード画面が外れるまで落下を止める。
            if (m_titleCar)
            {
                if (auto body = m_titleCar->FindComponent<Component::Rigidbody>())
                {
                    body->Deactivation();
                }
            }
        }

        /// <summary>
        /// ロード画面が取り除かれたら、タイトル演出を開始する。
        /// </summary>
        void TitleScene::OnResume()
        {
            StartIntro();
        }

        /// <summary>
        /// 車の落下、着地の砂埃、ロゴの表示待ちを開始する内部関数
        /// </summary>
        void TitleScene::StartIntro()
        {
            if (m_introStarted)
            {
                return;
            }

            m_introStarted = true;

            if (m_logo)
            {
                m_logo->StartIntro();
            }

            if (m_titleCar)
            {
                if (auto body = m_titleCar->FindComponent<Component::Rigidbody>())
                {
                    body->Activation();
                }
            }

            if (m_landingDust)
            {
                m_landingDust->BeginInitialFall();
            }
        }
    }  // namespace Scene
}  // namespace Game
