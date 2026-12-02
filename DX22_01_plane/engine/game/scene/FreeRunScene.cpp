//インクルード=================================================
#include "FreeRunScene.h"

#include <array>
#include <string>
#include <utility>

#include "SceneTypes.h"
#include "engine/AssetLoader.h"
#include "engine/ShaderType.h"
#include "engine/game/component/DesertRenderer.h"
#include "engine/game/component/Rigidbody.h"
#include "engine/game/component/SandDustRenderer.h"
#include "engine/game/component/TireTrackEmitter.h"
#include "engine/game/object/Car.h"
#include "engine/game/object/GameObjectContainer.h"
#include "engine/game/object/Ground.h"
#include "engine/game/object/MainCamera.h"
#include "engine/game/object/SkyBox.h"
#include "engine/game/object/SpeedMeter.h"
#include "engine/game/object/SunLight.h"
#include "engine/game/object/SuspensionTuningPanel.h"
#include "engine/game/object/UICamera.h"
#include "engine/system/debug/Logger.h"
#include "engine/system/scene/SceneFactory.h"

// API
#include "engine/api/AudioManagerAPI.h"
#include "engine/api/InputManagerAPI.h"
#include "engine/api/SceneManagerAPI.h"
#include "engine/api/TimerAPI.h"

// シーンをファクトリーに登録
REGISTER_SCENE(Game::Scene::FreeRunScene);

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Scene
    {
        namespace
        {
            bool isFirst = true;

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

            // スピードメーターの盤面と針
            const std::string SPEED_METER_BASE_TEXTURE   = "Assets/Texture/speedometer_base.png";
            const std::string SPEED_METER_NEEDLE_TEXTURE = "Assets/Texture/speedometer_needle.png";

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
        FreeRunScene::FreeRunScene() :
            GameScene(FREE_RUN_SCENE)
        {}

        /// <summary>
        /// 非同期でロードする必要のあるアセットを読み込む
        /// </summary>
        /// <returns>ロードに成功したかどうか</returns>
        bool FreeRunScene::OnLoadAsync()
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

            for (const auto& path : {SKY_BOX_TEXTURE, SPEED_METER_BASE_TEXTURE, SPEED_METER_NEEDLE_TEXTURE, SAND_DUST_TEXTURE})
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
        /// フリー走行に必要なコース、車、サスペンション調整UIを初期化する
        /// </summary>
        void FreeRunScene::OnInitialize()
        {
            using Graphics::Assets::ShaderType;

            isFirst = true;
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

            m_container.AddGameObject<Object::SunLight>("SunLight", Core::Layer::WORLD_OBJECT, this);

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

            // 操作する車
            auto carMesh = Graphics::Assets::GetLoadedStaticMesh(CAR_MODEL_PATH, CAR_MODEL_DIR, true);
            auto car     = m_container.AddGameObject<Object::Car>("Car", Core::Layer::WORLD_OBJECT, this, carMesh);
            if (car)
            {
                if (auto renderer = car->FindComponent<Component::MeshRenderer>())
                {
                    renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Vertex, VS_STADARD));
                    renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Pixel, PS_PHONG));
                }
            }

            // 車輪の接地に連動するタイヤ跡と砂埃
            if (ground && car)
            {
                if (auto surface = ground->FindComponent<Component::DesertRenderer>())
                {
                    if (auto tracks = car->AddComponent<Component::TireTrackEmitter>(surface))
                    {
                        tracks->SetOwnerCar(car);
                    }
                }

                if (auto groundBody = ground->FindComponent<Component::Rigidbody>())
                {
                    auto dustTex = Graphics::Assets::GetLoadedTexture(SAND_DUST_TEXTURE);
                    if (auto dust = car->AddComponent<Component::SandDustRenderer>(groundBody, dustTex))
                    {
                        dust->SetOwnerCar(car);
                        dust->BeginInitialFall();

                        dust->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Vertex, VS_SAND_DUST));
                        dust->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Pixel, PS_UNLIT));
                    }
                }
            }

            // 走行UI。速度計と調整パネルは同じ車を参照する。
            spriteShaders.vertex = Graphics::Assets::GetLoadedShader(ShaderType::Vertex, VS_UNLIT);
            spriteShaders.pixel  = Graphics::Assets::GetLoadedShader(ShaderType::Pixel, PS_UNLIT);

            auto speedMeter = m_container.AddGameObject<Object::SpeedMeter>("SpeedMeter", Core::Layer::UI, this, std::move(spriteShaders));
            if (speedMeter)
            {
                speedMeter->SetTextures(Graphics::Assets::GetLoadedTexture(SPEED_METER_BASE_TEXTURE), Graphics::Assets::GetLoadedTexture(SPEED_METER_NEEDLE_TEXTURE));
                speedMeter->SetTarget(car);
            }

            auto panel = m_container.AddGameObject<Object::SuspensionTuningPanel>("SuspensionTuningPanel", Core::Layer::UI, this);
            if (panel)
            {
                panel->SetTarget(car);
                panel->Deactivation();
            }

            // 追従カメラとUI用カメラ
            auto mainCam = m_container.AddGameObject<Object::MainCamera>("MainCamera", Core::Layer::SYSTEM, this);
            if (mainCam)
            {
                mainCam->SetTarget(car->GetTransform());
            }

            m_container.AddGameObject<Object::UICamera>("UICamera", Core::Layer::SYSTEM, this);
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

                (void)API::Scene().LoadScene(TITLE_SCENE, {LOAD_SCENE});
            }
        }

        /// <summary>
        /// 再開処理
        /// </summary>
        void FreeRunScene::OnResume()
        {
            if (!isFirst)
            {
                return;
            }

            auto panel = Object::GameObject::FindByName<Object::GameObject>("SuspensionTuningPanel");
            if (panel)
            {
                panel->Activation();
            }

            isFirst = false;
        }
    }  // namespace Scene
}  // namespace Game
