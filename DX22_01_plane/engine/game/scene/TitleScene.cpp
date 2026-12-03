//インクルード=================================================
#include "TitleScene.h"

#include <cmath>

#include "Engine/Game/Component/MeshRenderer.h"
#include "Engine/Game/Component/Rigidbody.h"
#include "Engine/Game/Component/SandDustRenderer.h"
#include "Engine/Game/Component/SpriteRenderer.h"
#include "Engine/Game/Component/Transform.h"
#include "Engine/Game/Object/GameObjectContainer.h"
#include "Engine/Game/Object/Ground.h"
#include "Engine/Game/Object/SkyBox.h"
#include "Engine/Game/Object/StaticCar.h"
#include "Engine/Game/Object/SunLight.h"
#include "Engine/Game/Object/TitleCamera.h"
#include "Engine/Game/Object/UICamera.h"
#include "Engine/Game/Object/UIObject.h"
#include "Engine/Graphics/Assets/AssetLoader.h"
#include "Engine/Graphics/Assets/ShaderType.h"
#include "Engine/System/Debug/Logger.h"
#include "Engine/System/Scene/SceneFactory.h"
#include "SceneTypes.h"

// API
#include "Engine/API/AudioManagerAPI.h"
#include "Engine/API/InputManagerAPI.h"
#include "Engine/API/SceneManagerAPI.h"
#include "Engine/API/TimerAPI.h"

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

            constexpr float LOGO_TARGET_Y            = 150.0f;
            constexpr float START_TEXT_FADE_DELAY    = 1.0f;  // ロゴ到着からフェードイン開始までの時間（秒）
            constexpr float START_TEXT_FADE_DURATION = 1.0f;  // フェードイン時間（秒）
            constexpr float START_TEXT_MIN_ALPHA     = 0.0f;  // 待機中の最低不透明度（0～1）
            constexpr float START_TEXT_MAX_ALPHA     = 1.0f;  // 待機中の最高不透明度（0～1）
            constexpr float START_TEXT_PULSE_PERIOD  = 2.4f;  // 明滅が一巡する時間（秒）
            constexpr float START_LOAD_DELAY         = 1.0f;  // 入力からロード開始までの時間（秒）

            //Carアセット
            //3Dモデルデータ
            const std::u8string CAR_MODEL = u8"Assets/Model/car/tinker.fbx";
            const std::string CAR_MODEL_PATH(reinterpret_cast<const char*>(CAR_MODEL.c_str()), CAR_MODEL.size());
            //テクスチャディレクトリ
            const std::string CAR_MODEL_DIR = "Assets/Model/car";

            //Groundアセット
            //3Dモデルデータ
            const std::u8string GROUND_MODEL = u8"Assets/Model/terrain/Desert.fbx";
            const std::string GROUND_MODEL_PATH(reinterpret_cast<const char*>(GROUND_MODEL.c_str()), GROUND_MODEL.size());
            //テクスチャディレクトリ
            const std::string GROUND_MODEL_DIR = "Assets/Model/terrain";

            // スカイボックスアセット
            const std::string SKY_BOX_TEXTURE = "Assets/Texture/sky_box3.jpg";

            // 砂埃アセット
            const std::string SAND_DUST_TEXTURE = "Assets/Texture/sand_dust.png";

            // タイトルロゴアセット
            const std::string TITLE_TEXT = "Assets/Sprite/TitleText.png";
            const std::string START_TEXT = "Assets/Sprite/StartText.png";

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
            m_logoPosY(500.0f),
            m_isLogoMoving(false),
            m_logoMoveCount(0.0f),
            m_startTextTime(-START_TEXT_FADE_DELAY),
            m_startState(StartState::WaitingForInput),
            m_loadWaitTime(0.0f),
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

            for (const auto& path : {SKY_BOX_TEXTURE, TITLE_TEXT, START_TEXT, SAND_DUST_TEXTURE})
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

            // タイトルロゴの初期位置と表示サイズ
            m_logo = m_container.AddGameObject<Object::UIObject>("text1", Core::Layer::UI, this);
            if (m_logo)
            {
                m_logo->SetTexture(Graphics::Assets::GetLoadedTexture(TITLE_TEXT));

                auto logoTransform = m_logo->GetTransform();
                logoTransform->SetPosition(0.0f, 500.0f, 0.0f);
                logoTransform->SetScale(800.0f, 200.0f, 0.0f);
            }

            // スタート案内は画面中央の少し下に置き、ロゴが止まるまで透明にする。
            auto startText = m_container.AddGameObject<Object::UIObject>("StartText", Core::Layer::UI, this);
            if (startText)
            {
                startText->SetTexture(Graphics::Assets::GetLoadedTexture(START_TEXT));

                auto startTransform = startText->GetTransform();
                startTransform->SetPosition(0.0f, -150.0f, 0.0f);
                startTransform->SetScale(289.0f, 37.0f, 1.0f);

                if (m_startTextRenderer = startText->FindComponent<Component::SpriteRenderer>())
                {
                    m_startTextRenderer->SetColor(1.0f, 1.0f, 1.0f, 0.0f);
                }
            }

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
        /// タイトルシーンの更新処理
        /// </summary>
        void TitleScene::OnUpdate()
        {
            if (!m_introStarted || m_startState == StartState::Loading)
            {
                return;
            }

            const float deltaTime = API::Timer().GetDeltaTime();
            m_logoMoveCount += deltaTime;
            if (m_logoMoveCount >= 2.0f)
            {
                m_isLogoMoving = true;
            }

            if (m_isLogoMoving)
            {
                m_logoPosY = std::max(LOGO_TARGET_Y, m_logoPosY - 500.0f * deltaTime);
                auto tf    = m_logo->GetTransform();
                tf->SetPosition(0.0f, m_logoPosY, 0.0f);
            }

            if (m_startState == StartState::WaitingForLoad)
            {
                m_loadWaitTime += deltaTime;
            }
            else if (API::Input().IsKeyTrigger(VK_RETURN) || API::Input().IsButtonTrigger(XINPUT_A))
            {
                m_startState = StartState::WaitingForLoad;
                if (m_startTextRenderer)
                {
                    m_startTextRenderer->SetColor(1.0f, 1.0f, 1.0f, 1.0f);
                }
            }

            if (m_startState == StartState::WaitingForLoad)
            {
                if (m_loadWaitTime >= START_LOAD_DELAY)
                {
                    m_startState = StartState::Loading;
                    API::Scene().LoadScene(FREE_RUN_SCENE, {LOAD_SCENE});
                }
                return;
            }

            if (m_startTextRenderer && m_logoPosY <= LOGO_TARGET_Y)
            {
                m_startTextTime += deltaTime;
                if (m_startTextTime < 0.0f)
                {
                    return;
                }

                float alpha = START_TEXT_MAX_ALPHA;
                if (m_startTextTime < START_TEXT_FADE_DURATION)
                {
                    alpha *= m_startTextTime / START_TEXT_FADE_DURATION;
                }
                else if (START_TEXT_PULSE_PERIOD > 0.0f)
                {
                    const float phase = (m_startTextTime - START_TEXT_FADE_DURATION) / START_TEXT_PULSE_PERIOD;
                    const float pulse = 0.5f * (1.0f + std::cos(DirectX::XM_2PI * phase));
                    alpha             = START_TEXT_MIN_ALPHA + (START_TEXT_MAX_ALPHA - START_TEXT_MIN_ALPHA) * pulse;
                }
                m_startTextRenderer->SetColor(1.0f, 1.0f, 1.0f, alpha);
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
