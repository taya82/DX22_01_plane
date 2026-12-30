//インクルード=================================================
#include "DrivingCourse.h"

#include <stdexcept>
#include <string>

#include "Engine/Game/Component/CarRecovery.h"
#include "Engine/Game/Component/DesertRenderer.h"
#include "Engine/Game/Component/MeshCollider.h"
#include "Engine/Game/Component/Rigidbody.h"
#include "Engine/Game/Component/SandDustRenderer.h"
#include "Engine/Game/Component/SpriteRenderer.h"
#include "Engine/Game/Component/TireTrackEmitter.h"
#include "Engine/Game/Data/FreeRunPanelStyle.h"
#include "Engine/Game/Data/TimeAttackCanvas.h"
#include "Engine/Game/Object/Car.h"
#include "Engine/Game/Object/Ground.h"
#include "Engine/Game/Object/RecoveryDisplay.h"
#include "Engine/Game/Object/SkyBox.h"
#include "Engine/Game/Object/SpeedMeter.h"
#include "Engine/Game/Object/StageWall.h"
#include "Engine/Game/Object/SunLight.h"
#include "Engine/Game/Object/UICamera.h"
#include "Engine/Graphics/Assets/AssetLoader.h"
#include "Engine/Graphics/Assets/ShaderType.h"
#include "Engine/System/Debug/Logger.h"
#include "GameScene.h"
#include "UIAssets.h"

// API
#include "Engine/API/PhysicsManagerAPI.h"

namespace Game
{
    namespace Scene
    {
        namespace DrivingCourse
        {
            namespace
            {
                // 車と地形のモデル、テクスチャディレクトリ
                const std::string CAR_MODEL_PATH = "Assets/Model/Car/Tinker.mesh";
                const std::string CAR_MODEL_DIR  = "Assets/Model/Car";

                // 衝突判定に使う三角形の順序を維持するため、区画分割は描画用の読み込み時だけ行う。
                constexpr unsigned int GROUND_GRID_DIVISIONS = 16;
                const std::string GROUND_MODEL_PATH          = "Assets/Model/Terrain/Desert.mesh";
                const std::string GROUND_MODEL_DIR  = "Assets/Model/Terrain";

                // 描画側のTransformと大きさを揃えるため、Cooking前にゲーム単位へ変換する。
                constexpr System::Physics::CollisionMeshLoadOptions GROUND_COLLISION_OPTIONS {.unitScale = 0.01f};

                // 約5km四方の砂漠の端から約20m内側を囲む。地形の下からジャンプ時の高さまで覆う。
                constexpr float WALL_DISTANCE = 2480.0f;
                constexpr float WALL_WIDTH    = WALL_DISTANCE * 2.0f;
                constexpr float WALL_HEIGHT   = 700.0f;
                constexpr float WALL_CENTER_Y = 250.0f;
                constexpr Object::StageWall::Placement STAGE_WALLS[] = {
                    {{0.0f, WALL_CENTER_Y, WALL_DISTANCE}, 0.0f, WALL_WIDTH, WALL_HEIGHT},
                    {{WALL_DISTANCE, WALL_CENTER_Y, 0.0f}, 90.0f, WALL_WIDTH, WALL_HEIGHT},
                    {{0.0f, WALL_CENTER_Y, -WALL_DISTANCE}, 180.0f, WALL_WIDTH, WALL_HEIGHT},
                    {{-WALL_DISTANCE, WALL_CENTER_Y, 0.0f}, -90.0f, WALL_WIDTH, WALL_HEIGHT},
                };

                // スカイボックスアセット
                const std::string SKY_BOX_TEXTURE = "Assets/Texture/SkyBox.jpg";

                // 砂埃アセット
                const std::string SAND_DUST_TEXTURE = "Assets/Texture/SandDust.png";

                // スピードメーターの盤面と針
                const std::string SPEED_METER_BASE_TEXTURE   = "Assets/Sprite/SpeedMeter_Base.png";
                const std::string SPEED_METER_NEEDLE_TEXTURE = "Assets/Sprite/SpeedMeter_Needle.png";

                // シェーダーアセット
                const std::string VS_STANDARD   = "Assets/Shader/VS/VS_Standard.hlsl";
                const std::string VS_SKY        = "Assets/Shader/VS/VS_SkyBox.hlsl";
                const std::string VS_SAND_DUST  = "Assets/Shader/VS/VS_SandDust.hlsl";
                const std::string PS_CAR        = "Assets/Shader/PS/PS_Car.hlsl";
                const std::string PS_DESERT     = "Assets/Shader/PS/PS_Desert.hlsl";
                const std::string PS_SKY        = "Assets/Shader/PS/PS_SkyBox.hlsl";
                const std::string PS_STAGE_WALL = "Assets/Shader/PS/PS_StageWall.hlsl";
            }  // namespace

            /// <summary>
            /// 砂漠の描画用メッシュと衝突メッシュを事前に読み込む
            /// </summary>
            /// <param name="sceneName">読み込みを要求したシーンの名前</param>
            /// <returns>ロードに成功したかどうか</returns>
            bool LoadGroundAssets(const std::string& sceneName)
            {
                if (!Graphics::Assets::LoadStaticMesh(GROUND_MODEL_PATH, GROUND_MODEL_DIR, GROUND_GRID_DIVISIONS)
                    || !API::Physics().PreloadCollisionMesh(GROUND_MODEL_PATH, GROUND_COLLISION_OPTIONS))
                {
                    System::Debug::Logger::Warn("Failed to preload required asset in ", sceneName, ": ", GROUND_MODEL_PATH);
                    return false;
                }

                return true;
            }

            /// <summary>
            /// 砂漠の地形を登録し、事前に読み込んだメッシュを設定する
            /// </summary>
            /// <param name="scene">地形を登録するシーン</param>
            /// <returns>生成した地形</returns>
            my::observer_ptr<Object::Ground> CreateGround(GameScene& scene)
            {
                using Graphics::Assets::ShaderType;

                auto ground = scene.AddGameObject<Object::Ground>("ground", Core::Layer::WORLD_OBJECT);
                if (!ground)
                {
                    throw std::runtime_error("Failed to create ground");
                }

                ground->SetModel(Graphics::Assets::GetLoadedStaticMesh(GROUND_MODEL_PATH, GROUND_MODEL_DIR, GROUND_GRID_DIVISIONS));
                if (auto renderer = ground->GetModelRenderer())
                {
                    renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Vertex, VS_STANDARD));
                    renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Pixel, PS_DESERT));
                }

                auto collider = ground->FindComponent<Component::MeshCollider>();
                auto mesh     = API::Physics().GetLoadedCollisionMesh(GROUND_MODEL_PATH, GROUND_COLLISION_OPTIONS);
                if (!collider || !mesh || !collider->SetMesh(mesh))
                {
                    throw std::runtime_error("Failed to initialize ground collision");
                }

                return ground;
            }

            /// <summary>
            /// 非同期でロードする必要のあるアセットを読み込む
            /// </summary>
            /// <returns>ロードに成功したかどうか</returns>
            bool LoadAssets(const std::string& sceneName)
            {
                using Graphics::Assets::ShaderType;

                const auto failed = [&sceneName](const std::string& path)
                {
                    System::Debug::Logger::Warn("Failed to preload required asset in ", sceneName, ": ", path);
                    return false;
                };

                if (!Graphics::Assets::LoadStaticMesh(CAR_MODEL_PATH, CAR_MODEL_DIR))
                {
                    return failed(CAR_MODEL_PATH);
                }

                if (!LoadGroundAssets(sceneName))
                {
                    return false;
                }

                for (const auto& path : {SKY_BOX_TEXTURE,
                                         SPEED_METER_BASE_TEXTURE,
                                         SPEED_METER_NEEDLE_TEXTURE,
                                         SAND_DUST_TEXTURE,
                                         UIAssets::COUNTDOWN_TEXTURE,
                                         UIAssets::GO_TEXTURE})
                {
                    if (!Graphics::Assets::PreloadTexture(path))
                    {
                        return failed(path);
                    }
                }

                for (const auto& path : {VS_STANDARD, UIAssets::VS_UNLIT, VS_SKY, VS_SAND_DUST})
                {
                    if (!Graphics::Assets::PreloadShader(ShaderType::Vertex, path))
                    {
                        return failed(path);
                    }
                }

                for (const auto& path : {UIAssets::PS_UNLIT, PS_CAR, PS_DESERT, PS_SKY, PS_STAGE_WALL})
                {
                    if (!Graphics::Assets::PreloadShader(ShaderType::Pixel, path))
                    {
                        return failed(path);
                    }
                }

                return true;
            }

            /// <summary>
            /// 砂漠の走行に共通するオブジェクトをシーンへ登録する
            /// </summary>
            /// <param name="scene">オブジェクトを登録するシーン</param>
            /// <param name="startPosition">開始位置</param>
            /// <param name="startYaw">開始時の車の向き（度）</param>
            /// <returns>砂漠の走行に共通するオブジェクト</returns>
            Objects Create(GameScene& scene, const DirectX::SimpleMath::Vector3& startPosition, float startYaw)
            {
                using Graphics::Assets::ShaderType;

                // 背景の全天球画像を設定する。
                auto sky = scene.AddGameObject<Object::SkyBox>("SkyBox", Core::Layer::BACKGROUND);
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

                scene.AddGameObject<Object::SunLight>("SunLight", Core::Layer::WORLD_OBJECT);

                // 砂漠の地形
                auto ground = CreateGround(scene);

                // 操作する車
                my::observer_ptr<Component::CarRecovery> recovery;
                auto car = scene.AddGameObject<Object::Car>("Car", Core::Layer::WORLD_OBJECT, startPosition, startYaw);
                if (car)
                {
                    recovery = car->AddComponent<Component::CarRecovery>(WALL_DISTANCE, WALL_CENTER_Y - WALL_HEIGHT * 0.5f);
                    car->SetModel(Graphics::Assets::GetLoadedStaticMesh(CAR_MODEL_PATH, CAR_MODEL_DIR));
                    if (auto renderer = car->GetModelRenderer())
                    {
                        renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Vertex, VS_STANDARD));
                        renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Pixel, PS_CAR));
                    }

                    // 車輪の接地に連動するタイヤ跡と砂埃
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
                            dust->SetDustTexture(Graphics::Assets::GetLoadedTexture(SAND_DUST_TEXTURE));
                            dust->SetOwnerCar(car);
                            dust->BeginInitialFall();

                            dust->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Vertex, VS_SAND_DUST));
                            dust->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Pixel, UIAssets::PS_UNLIT));
                        }
                    }

                    // 走行シーンだけに外周の壁を配置する。
                    int wallNumber = 1;
                    for (const auto& placement : STAGE_WALLS)
                    {
                        const auto name = "StageWall" + std::to_string(wallNumber++);
                        auto wall       = scene.AddGameObject<Object::StageWall>(name, Core::Layer::WORLD_OBJECT, placement, car->GetTransform());
                        if (!wall)
                        {
                            throw std::runtime_error("Failed to initialize " + name);
                        }
                        if (auto renderer = wall->FindComponent<Component::SpriteRenderer>())
                        {
                            renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Vertex, UIAssets::VS_UNLIT));
                            renderer->SetShader(Graphics::Assets::GetLoadedShader(ShaderType::Pixel, PS_STAGE_WALL));
                        }
                    }
                }

                // 走行UI
                Object::FreeRunPanelStyle::RegisterFont();
                Object::TimeAttackCanvas::RegisterFont();
                auto display = scene.AddGameObject<Object::RecoveryDisplay>("RecoveryDisplay", Core::Layer::UI);
                if (!recovery || !display)
                {
                    throw std::runtime_error("Failed to initialize car recovery");
                }
                display->SetTarget(recovery);

                auto speedMeter = scene.AddGameObject<Object::SpeedMeter>("SpeedMeter", Core::Layer::UI);
                if (speedMeter)
                {
                    UIAssets::SetShaders(*speedMeter);
                    speedMeter->SetTextures(Graphics::Assets::GetLoadedTexture(SPEED_METER_BASE_TEXTURE),
                                            Graphics::Assets::GetLoadedTexture(SPEED_METER_NEEDLE_TEXTURE));
                    speedMeter->SetTarget(car);
                    speedMeter->Deactivation();
                }

                scene.AddGameObject<Object::UICamera>("UICamera", Core::Layer::SYSTEM);
                return {car, speedMeter, recovery};
            }
        }  // namespace DrivingCourse
    }  // namespace Scene
}  // namespace Game
