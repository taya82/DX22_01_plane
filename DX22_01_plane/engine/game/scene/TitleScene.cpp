//インクルード=================================================
#include "TitleScene.h"

#include <utility>

#include "SceneTypes.h"
#include "engine/AssetLoader.h"
#include "engine/ShaderType.h"
#include "engine/game/component/MeshRenderer.h"
#include "engine/game/component/Rigidbody.h"
#include "engine/game/component/SandDustRenderer.h"
#include "engine/game/component/Transform.h"
#include "engine/game/object/GameObjectContainer.h"
#include "engine/game/object/Ground.h"
#include "engine/game/object/SkyBox.h"
#include "engine/game/object/StaticCar.h"
#include "engine/game/object/SunLight.h"
#include "engine/game/object/TitleCamera.h"
#include "engine/game/object/UICamera.h"
#include "engine/game/object/UIObject.h"
#include "engine/system/debug/Logger.h"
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

            //Carアセット
            //3Dモデルデータ
            const std::u8string CAR_MODEL = u8"assets/model/car/tinker.fbx";
            const std::string CAR_MODEL_PATH(reinterpret_cast<const char*>(CAR_MODEL.c_str()), CAR_MODEL.size());
            //テクスチャディレクトリ
            const std::string CAR_MODEL_DIR = "assets/model/car";

            //Groundアセット
            //3Dモデルデータ
            const std::u8string GROUND_MODEL = u8"assets/model/terrain/Desert.fbx";
            const std::string GROUND_MODEL_PATH(reinterpret_cast<const char*>(GROUND_MODEL.c_str()), GROUND_MODEL.size());
            //テクスチャディレクトリ
            const std::string GROUND_MODEL_DIR = "assets/model/terrain";

            // スカイボックスアセット
            const std::string SKY_BOX_TEXTURE = "assets/texture/sky_box3.jpg";

            // 砂埃アセット
            const std::string SAND_DUST_TEXTURE = "assets/texture/sand_dust.png";

            // タイトルロゴアセット
            const std::string LOGO_TEXTURE = "assets/texture/titletext.png";

            // シェーダーアセット
            const std::string VS_STADARD   = "assets/shader/vs/VS_Standard.hlsl";
            const std::string VS_UNLIT     = "assets/shader/vs/VS_UnlitTexture.hlsl";
            const std::string VS_SKY       = "assets/shader/vs/VS_SkyBox.hlsl";
            const std::string VS_SAND_DUST = "assets/shader/vs/VS_SandDust.hlsl";
            const std::string PS_UNLIT     = "assets/shader/ps/PS_UnlitTexture.hlsl";
            const std::string PS_PHONG     = "assets/shader/ps/PS_PhongShading.hlsl";
            const std::string PS_DESERT    = "assets/shader/ps/PS_Desert.hlsl";
            const std::string PS_SKY       = "assets/shader/ps/PS_SkyBox.hlsl";

            Object::UIObject::SpriteShaders spriteShaders;
        }  // namespace

        /// <summary>
        /// シーンの名前を初期化
        /// </summary>
        TitleScene::TitleScene() :
            GameScene(TITLE_SCENE),
            m_logoPosY(500.0f),
            m_isLogoMoving(false),
            m_logoMoveCount(0.0f),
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

            for (const auto& path : {SKY_BOX_TEXTURE, LOGO_TEXTURE, SAND_DUST_TEXTURE})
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
            auto carMesh = Graphics::Assets::GetLoadedStaticMesh(CAR_MODEL_PATH, CAR_MODEL_DIR, true);
            m_titleCar   = m_container.AddGameObject<Object::StaticCar>("Car", Core::Layer::WORLD_OBJECT, this, carMesh);
            if (m_titleCar)
            {
                if (auto renderer = m_titleCar->FindComponent<Component::MeshRenderer>())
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

            // タイトルロゴの初期位置と表示サイズ
            spriteShaders.vertex = Graphics::Assets::GetLoadedShader(ShaderType::Vertex, VS_UNLIT);
            spriteShaders.pixel  = Graphics::Assets::GetLoadedShader(ShaderType::Pixel, PS_UNLIT);

            m_logo = m_container.AddGameObject<Object::UIObject>("text1", Core::Layer::UI, this, std::move(spriteShaders));
            if (m_logo)
            {
                m_logo->SetTexture(Graphics::Assets::GetLoadedTexture(LOGO_TEXTURE));

                auto logoTransform = m_logo->GetTransform();
                logoTransform->SetPosition(0.0f, 500.0f, 0.0f);
                logoTransform->SetScale(800.0f, 200.0f, 0.0f);
            }

            // 砂漠の地形
            auto groundMesh = Graphics::Assets::GetLoadedStaticMesh(GROUND_MODEL_PATH, GROUND_MODEL_DIR, true);
            auto ground     = m_container.AddGameObject<Object::Ground>("ground", Core::Layer::WORLD_OBJECT, this, groundMesh);
            if (ground)
            {
                if (auto renderer = ground->FindComponent<Component::MeshRenderer>())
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
                    auto dustTex  = Graphics::Assets::GetLoadedTexture(SAND_DUST_TEXTURE);
                    m_landingDust = m_titleCar->AddComponent<Component::SandDustRenderer>(groundBody, dustTex);
                    if (m_landingDust)
                    {
                        m_landingDust->SetOwnerCar(m_titleCar);
                        m_landingDust->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Vertex, VS_SAND_DUST));
                        m_landingDust->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Pixel, PS_UNLIT));
                    }
                }
            }

            const auto loadHandle  = API::Scene().GetTransitionLoadHandle();
            const bool waitForFade = static_cast<bool>(loadHandle.pStatus);
            if (waitForFade)
            {
                // ロード画面が外れるまで、車を初期位置に待機させる。
                if (m_titleCar)
                {
                    m_titleCar->Deactivation();
                }
            }
            else
            {
                // 初回起動は従来どおり、すぐに演出を開始する。
                StartIntro();
            }
        }

        /// <summary>
        /// タイトルシーンの更新処理
        /// </summary>
        void TitleScene::OnUpdate()
        {
            if (!m_introStarted)
            {
                return;
            }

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
                (void)API::Scene().LoadScene(FREE_RUN_SCENE, {LOAD_SCENE});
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

            if (m_titleCar)
            {
                m_titleCar->Activation();
            }

            if (m_landingDust)
            {
                m_landingDust->BeginInitialFall();
            }
        }
    }  // namespace Scene
}  // namespace Game
