//インクルード=================================================
#include "TitleScene.h"

#include <string>

#include "Engine/Game/Component/DesertRenderer.h"
#include "Engine/Game/Component/MeshRenderer.h"
#include "Engine/Game/Component/Rigidbody.h"
#include "Engine/Game/Component/SandDustRenderer.h"
#include "Engine/Game/Component/TireTrackEmitter.h"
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
#include "Engine/API/InputManagerAPI.h"

// シーンをファクトリーに登録
REGISTER_SCENE(Game::Scene::TitleScene);

using Graphics::Assets::ShaderType;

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
            const std::string PS_CAR       = "Assets/Shader/PS/PS_Car.hlsl";
            const std::string PS_DESERT    = "Assets/Shader/PS/PS_Desert.hlsl";
            const std::string PS_SKY       = "Assets/Shader/PS/PS_SkyBox.hlsl";

            /// <summary>
            /// 決定ボタンが押されたかどうかを判定する
            /// </summary>
            /// <returns>押された場合は true、それ以外は false</returns>
            bool ConfirmPressed()
            {
                return API::Input().IsKeyTrigger(VK_RETURN) || API::Input().IsButtonTrigger(XINPUT_A);
            }
        }  // namespace

        /// <summary>
        /// ロゴの演出から始まるタイトルシーンとして初期化する
        /// </summary>
        TitleScene::TitleScene() :
            TitleScene(TITLE_SCENE, StartScreen::Logo)
        {}

        /// <summary>
        /// シーンの名前と、最初に表示する画面を初期化
        /// </summary>
        /// <param name="sceneName">シーンの名前</param>
        /// <param name="startScreen">最初に表示する画面</param>
        TitleScene::TitleScene(std::string_view sceneName, StartScreen startScreen) :
            GameScene(sceneName),
            m_startScreen(startScreen),
            m_introStarted(false)
        {}

        /// <summary>
        /// 非同期でロードする必要のあるアセットを読み込む
        /// </summary>
        /// <returns>ロードに成功したかどうか</returns>
        bool TitleScene::OnLoadAsync()
        {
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

            for (const auto& path : {PS_CAR, PS_UNLIT, PS_DESERT, PS_SKY})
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
                    renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Pixel, PS_CAR));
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
            m_menu = m_container.AddGameObject<Object::StageSelectMenu>("StageSelectMenu", Core::Layer::UI, this);
            if (m_menu)
            {
                m_menu->SetOnCancel(
                    [this]()
                    {
                        ReturnToLogo();
                    });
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

                if (auto surface = ground->FindComponent<Component::DesertRenderer>())
                {
                    if (auto tracks = m_titleCar->AddComponent<Component::TireTrackEmitter>(surface))
                    {
                        tracks->SetOwnerCar(m_titleCar);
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
        /// ロゴで決定入力があればロゴを消し、消えたらステージ選択メニューを開く
        /// </summary>
        void TitleScene::OnUpdate()
        {
            if (!m_titleCar || !m_logo || !m_menu)
            {
                return;
            }

            if (m_logo->IsReady() && ConfirmPressed())
            {
                m_logo->FadeOut();
            }
            else if (m_logo->IsHidden())
            {
                m_menu->Open();
            }

            if (m_menu->GetState() == Object::StageSelectMenu::State::Loading)
            {
                if (auto body = m_titleCar->FindComponent<Component::Rigidbody>())
                {
                    body->RemoveConstraints(Component::RigidbodyConstraints::FreezePositionX);
                    body->RemoveConstraints(Component::RigidbodyConstraints::FreezePositionZ);
                }
                m_titleCar->SetControlsEnabled(true);
                m_titleCar->SetAutoForward(true);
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
        /// 車の落下と着地の砂埃を始め、最初の画面へ進める内部関数。
        /// ロゴから始める場合はロゴを降下させ、ステージ選択から始める場合はロゴを消す（メニューはOnUpdateが開く）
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
                if (m_startScreen == StartScreen::Logo)
                {
                    m_logo->StartIntro();
                }
                else
                {
                    m_logo->Hide();
                }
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

        /// <summary>
        /// ステージ選択メニューを閉じ、タイトルロゴを元の表示に戻す内部関数
        /// </summary>
        void TitleScene::ReturnToLogo()
        {
            if (m_menu)
            {
                m_menu->Close();
            }

            if (m_logo)
            {
                m_logo->Restore();
            }
        }
    }  // namespace Scene
}  // namespace Game
