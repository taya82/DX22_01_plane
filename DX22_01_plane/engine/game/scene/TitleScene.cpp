//インクルード=================================================
#include "TitleScene.h"

#include <array>
#include <string>

#include "DrivingCourse.h"
#include "Engine/Game/Component/CarAudio.h"
#include "Engine/Game/Component/DesertRenderer.h"
#include "Engine/Game/Component/MeshRenderer.h"
#include "Engine/Game/Component/PerspectiveCamera.h"
#include "Engine/Game/Component/Rigidbody.h"
#include "Engine/Game/Component/SandDustEmitter.h"
#include "Engine/Game/Component/SandDustRenderer.h"
#include "Engine/Game/Component/TireTrackEmitter.h"
#include "Engine/Game/Component/Transform.h"
#include "Engine/Game/Data/SoundRegistry.h"
#include "Engine/Game/Data/SuspensionSettingsIO.h"
#include "Engine/Game/Object/GameObjectContainer.h"
#include "Engine/Game/Object/Ground.h"
#include "Engine/Game/Object/SkyBox.h"
#include "Engine/Game/Object/StageSelectMenu.h"
#include "Engine/Game/Object/SunLight.h"
#include "Engine/Game/Object/TitleCamera.h"
#include "Engine/Game/Object/TitleCar.h"
#include "Engine/Game/Object/TitleLogo.h"
#include "Engine/Game/Object/UICamera.h"
#include "Engine/Graphics/Assets/AssetLoader.h"
#include "Engine/Graphics/Assets/ShaderType.h"
#include "Engine/System/Debug/Logger.h"
#include "Engine/System/Scene/SceneFactory.h"
#include "SceneTypes.h"
#include "UIAssets.h"

// API
#include "Engine/API/AudioManagerAPI.h"
#include "Engine/API/InputManagerAPI.h"
#include "Engine/API/TimerAPI.h"

// シーンをファクトリーに登録
REGISTER_SCENE(Game::Scene::TitleScene);

using Graphics::Assets::ShaderType;

namespace Game
{
    namespace Scene
    {
        namespace
        {
            constexpr DirectX::SimpleMath::Vector3 LANDING_POSITION {2000.0f, 12.0f, 2000.0f};
            constexpr float DROP_HEIGHT      = 18.0f;  // 着地点から落下開始位置までの高さ [m]
            constexpr float BGM_FADE_SECONDS = 2.0f;

            //Carアセット
            //3Dモデルデータ
            const std::string CAR_MODEL_PATH = "Assets/Model/Car/Tinker.mesh";
            //テクスチャディレクトリ
            const std::string CAR_MODEL_DIR = "Assets/Model/Car";

            // スカイボックスアセット
            const std::string SKY_BOX_TEXTURE = "Assets/Texture/SkyBox.jpg";

            // 砂埃アセット
            const std::string SAND_DUST_TEXTURE = "Assets/Texture/SandDust.png";

            // タイトルロゴ、スタート案内、ステージ選択
            const std::string TITLE_TEXT = "Assets/Sprite/TitleText.png";
            const std::string START_TEXT = "Assets/Sprite/StartText.png";
            const std::array<std::string, Object::StageSelectMenu::STAGE_COUNT> MENU_SPRITES {
                "Assets/Sprite/StageSelect/FreeRun.png",
                "Assets/Sprite/StageSelect/Stage01.png",
                "Assets/Sprite/StageSelect/Stage02.png",
                "Assets/Sprite/StageSelect/Stage03.png",
            };

            // シェーダーアセット
            const std::string VS_STADARD   = "Assets/Shader/VS/VS_Standard.hlsl";
            const std::string VS_SKY       = "Assets/Shader/VS/VS_SkyBox.hlsl";
            const std::string VS_SAND_DUST = "Assets/Shader/VS/VS_SandDust.hlsl";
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
            Data::SoundRegistry::PreloadTitle();

            const auto failed = [this](const std::string& path)
            {
                System::Debug::Logger::Warn("Failed to preload required asset in ", GetName(), ": ", path);
                return false;
            };

            if (!Graphics::Assets::LoadStaticMesh(CAR_MODEL_PATH, CAR_MODEL_DIR))
            {
                return failed(CAR_MODEL_PATH);
            }

            if (!DrivingCourse::LoadGroundAssets(GetName()))
            {
                return false;
            }

            for (const auto& path : {SKY_BOX_TEXTURE, TITLE_TEXT, START_TEXT, SAND_DUST_TEXTURE})
            {
                if (!Graphics::Assets::PreloadTexture(path))
                {
                    return failed(path);
                }
            }

            for (const auto& path : MENU_SPRITES)
            {
                if (!Graphics::Assets::PreloadTexture(path))
                {
                    return failed(path);
                }
            }

            for (const auto& path : {VS_STADARD, UIAssets::VS_UNLIT, VS_SKY, VS_SAND_DUST})
            {
                if (!Graphics::Assets::PreloadShader(ShaderType::Vertex, path))
                {
                    return failed(path);
                }
            }

            for (const auto& path : {PS_CAR, UIAssets::PS_UNLIT, PS_DESERT, PS_SKY})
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
            m_titleCar = m_container.AddGameObject<Object::TitleCar>("Car", Core::Layer::WORLD_OBJECT, this);
            if (m_titleCar)
            {
                m_titleCar->SetModel(Graphics::Assets::GetLoadedStaticMesh(CAR_MODEL_PATH, CAR_MODEL_DIR));
                const auto settings = Data::SuspensionSettingsIO::Load();
                m_titleCar->ApplyTuningProfile(settings.collection.presets[settings.collection.activePresetIndex].profile);
                if (auto renderer = m_titleCar->GetModelRenderer())
                {
                    renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Vertex, VS_STADARD));
                    renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Pixel, PS_CAR));
                }
                if (auto renderer = m_titleCar->FindComponent<Component::SandDustRenderer>())
                {
                    renderer->SetDustTexture(Graphics::Assets::GetLoadedTexture(SAND_DUST_TEXTURE));
                    renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Vertex, VS_SAND_DUST));
                    renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Pixel, UIAssets::PS_UNLIT));
                }
            }

            // 落下と走り込みのどちらも、同じ着地点を映す。
            auto cam = m_container.AddGameObject<Object::TitleCamera>("MainCamera", Core::Layer::SYSTEM, this);
            m_container.AddGameObject<Object::UICamera>("UICamera", Core::Layer::SYSTEM, this);
            m_container.AddGameObject<Object::SunLight>("SunLight", Core::Layer::WORLD_OBJECT, this);

            if (cam && m_titleCar)
            {
                cam->SetTarget(m_titleCar, LANDING_POSITION, m_startScreen == StartScreen::Logo);
                m_titleCamera = cam->FindComponent<Component::PerspectiveCamera>();
            }

            m_logo = m_container.AddGameObject<Object::TitleLogo>("TitleLogo", Core::Layer::UI, this);
            if (m_logo)
            {
                UIAssets::SetShaders(*m_logo);
                m_logo->SetTextures(Graphics::Assets::GetLoadedTexture(TITLE_TEXT), Graphics::Assets::GetLoadedTexture(START_TEXT));
            }

            m_menu = m_container.AddGameObject<Object::StageSelectMenu>("StageSelectMenu", Core::Layer::UI, this);
            if (m_menu)
            {
                UIAssets::SetShaders(*m_menu);
                for (int index = 0; index < Object::StageSelectMenu::STAGE_COUNT; ++index)
                {
                    m_menu->SetStageTexture(index, Graphics::Assets::GetLoadedTexture(MENU_SPRITES[index]));
                }
                m_menu->SetOnCancel(
                    [this]()
                    {
                        if (m_logo)
                        {
                            m_logo->FadeIn();
                        }
                    });
            }

            // 砂漠の地形
            auto ground = DrivingCourse::CreateGround(*this);

            // 着地時の砂埃には地面の Rigidbody と車の両方が必要。
            if (m_titleCar)
            {
                if (auto groundBody = ground->FindComponent<Component::Rigidbody>())
                {
                    m_landingDust = m_titleCar->FindComponent<Component::SandDustEmitter>();
                    if (m_landingDust)
                    {
                        m_landingDust->SetGroundBody(groundBody);
                    }
                }

                if (auto tracks = m_titleCar->FindComponent<Component::TireTrackEmitter>())
                {
                    tracks->SetSurface(ground->FindComponent<Component::DesertRenderer>());
                }

                // 復帰時は地形の準備後、ロード画面が明ける最初の物理更新から走り込む。
                if (m_startScreen == StartScreen::StageSelect)
                {
                    m_titleCar->StartDriveIn(LANDING_POSITION);
                    m_container.Refresh();
                }
                else if (auto body = m_titleCar->FindComponent<Component::Rigidbody>())
                {
                    // タイトルではロード画面が外れるまで落下を止める。
                    body->MovePosition(LANDING_POSITION + DirectX::SimpleMath::Vector3::UnitY * DROP_HEIGHT);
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
                API::Audio().Play("UiConfirmSE");
                m_logo->FadeOut();
            }
            else if (m_logo->IsHidden() && !m_titleCar->IsDrivingIn())
            {
                m_menu->Open();
            }

            if (m_menu->GetState() != Object::StageSelectMenu::State::Loading)
            {
                if (m_bgmFadeStarted)
                {
                    // 車は既に画面外のため、ロード失敗時はBGMと環境風だけを戻す。
                    API::Audio().Play("TitleBGM");
                    API::Audio().Play("DesertWindSE");
                    m_bgmFadeStarted = false;
                }
                return;
            }

            m_titleCar->SetControlsEnabled(true);
            m_titleCar->SetAutoForward(true);
            if (!m_bgmFadeStarted && m_titleCar->HasLaunched() && m_titleCamera)
            {
                const auto renderer = m_titleCar->GetModelRenderer();
                if (renderer && !m_titleCamera->Intersects(renderer->GetRenderBounds()))
                {
                    API::Audio().FadeOut("TitleBGM", BGM_FADE_SECONDS);
                    API::Audio().FadeOut("DesertWindSE", BGM_FADE_SECONDS);
                    if (auto audio = m_titleCar->FindComponent<Component::CarAudio>())
                    {
                        audio->FadeOutDrivingSounds(BGM_FADE_SECONDS);
                    }
                    m_bgmFadeStarted = true;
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
        /// 復帰時はロゴを隠し、タイトルではロゴと車の落下演出を開始する。
        /// </summary>
        void TitleScene::StartIntro()
        {
            if (m_introStarted)
            {
                return;
            }

            m_introStarted = true;
            API::Audio().Play("DesertWindSE");
            if (m_titleCar)
            {
                if (auto audio = m_titleCar->FindComponent<Component::CarAudio>())
                {
                    audio->StartDrivingSounds();
                }
            }

            if (m_startScreen == StartScreen::StageSelect)
            {
                if (m_logo)
                {
                    m_logo->Hide();
                    API::Audio().Play("TitleBGM");
                }
                return;
            }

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
