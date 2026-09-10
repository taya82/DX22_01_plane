#include "Car.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <string_view>

#include "Pole.h"
#include "Wheel.h"
#include "engine/ShaderType.h"
#include "engine/game/component/BoxCollider.h"
#include "engine/game/component/MeshRenderer.h"
#include "engine/game/component/Rigidbody.h"
#include "engine/game/component/Suspension.h"
#include "engine/game/component/Transform.h"
#include "engine/game/component/WheelCollider.h"
#include "engine/game/scene/GameScene.h"
#include "ground.h"

// API
#include "engine/api/AudioManagerAPI.h"
#include "engine/api/InputManagerAPI.h"
#include "engine/api/MeshManagerAPI.h"
#include "engine/api/ShaderManagerAPI.h"
#include "engine/api/TimerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        namespace
        {
            struct WheelVisualInfo
            {
                std::string_view nodeName;
            };

            // 物理車輪と同期するモデル内のタイヤノード。
            constexpr std::array<WheelVisualInfo, 4> WHEELS = {
                WheelVisualInfo {"Monster Truck wheel front right"},
                WheelVisualInfo {"Monster Truck wheel rear right"},
                WheelVisualInfo {"Monster Truck wheel front left"},
                WheelVisualInfo {"Monster Truck wheel rear left"},
            };

            constexpr float MODEL_SCALE  = 0.01f;
            constexpr float WHEEL_RADIUS = 0.9f;
            constexpr float WHEEL_WIDTH  = 0.9f;

            constexpr float FRONT_AXLE_Z = 1.7f;
            constexpr float REAR_AXLE_Z  = -1.4f;

            // 操作感の調整値。力による補助なので、速度や姿勢を目標へ直接固定しない。
            constexpr float LOW_SPEED_STEERING_DEGREES  = 45.0f;
            constexpr float HIGH_SPEED_STEERING_DEGREES = 35.0f;
            constexpr float STEERING_FADE_START_SPEED   = 8.0f;
            constexpr float STEERING_FADE_END_SPEED     = 30.0f;
            constexpr float STEERING_SPEED_DEGREES      = 240.0f;
            constexpr float STEERING_RETURN_DEGREES     = 300.0f;

            /// <summary>
            /// ホイール設定を作成する
            /// </summary>
            /// <param name="localAnchor">ローカルアンカー位置</param>
            /// <param name="tuning">サスペンションチューニング設定</param>
            /// <returns>サスペンションホイール設定</returns>
            Component::SuspensionWheelSettings CreateWheelSettings(const DSMath::Vector3& localAnchor,
                                                                   const Data::SuspensionAxleTuning& tuning)
            {
                return Component::SuspensionWheelSettings {
                    localAnchor,
                    0.9f,
                    tuning.springStiffness,
                    tuning.strokeLength,
                    tuning.compressionDamping,
                    tuning.reboundDamping,
                    tuning.bumpStopStartRatio,
                    tuning.bumpStopMaxForce,
                    tuning.maxForce,
                };
            }
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="layer">レイヤー</param>
        /// <param name="scene">所属しているシーン</param>
        Car::Car(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            GameObject(layer, scene)
        {}

        Car::~Car() = default;

        /// <summary>
        /// コンポーネントの追加と初期化
        /// </summary>
        void Car::Initialize()
        {
            GameObject::Initialize();

            m_pMeshRenderer = AddComponent<Component::MeshRenderer>();

            m_pTransform->SetPosition(0.0f, 25.0f, 0.0f);
            m_pTransform->SetScale(MODEL_SCALE, MODEL_SCALE, MODEL_SCALE);

            //3Dモデルデータ
            std::u8string modelFile = u8"assets/model/car/MonsterTruck.fbx";
            std::string tmpStr1(reinterpret_cast<const char*>(modelFile.c_str()), modelFile.size());
            //テクスチャディレクトリ
            std::string texDirectory = "assets/model/car";

            std::shared_ptr<const Graphics::Assets::MeshAsset> mesh =
                API::Mesh().LoadStaticMesh(tmpStr1, texDirectory, true);

            // メッシュとマテリアルをセット
            m_pMeshRenderer->SetShader(
                API::Shader().Load(Graphics::Assets::ShaderType::Vertex, "assets/shader/vs/VS_Standard.hlsl"));
            m_pMeshRenderer->SetShader(
                API::Shader().Load(Graphics::Assets::ShaderType::Pixel, "assets/shader/ps/PS_PhongShading.hlsl"));
            m_pMeshRenderer->SetMesh(std::move(mesh));

            // タイヤノードのインデックスを取得する
            InitializeWheelNodes();

            // 2. Rigidbody (物理) 追加
            m_pRigidbody = AddComponent<Component::Rigidbody>();
            m_pRigidbody->SetMass(250.0f);
            m_pRigidbody->SetDrag(0.1f);  // 空気抵抗+転がり抵抗（調整が必要）
            m_pRigidbody->SetUseGravity(true);
            m_pRigidbody->SetSolverIterations(32, 8);
            m_pRigidbody->SetUseSpeculativeCCD(true);

            // 3. Collider (当たり判定形状) 追加
            my::observer_ptr<Component::BoxCollider> mainCollider = AddComponent<Component::BoxCollider>();
            mainCollider->SetSize({3.0f, 2.0f, 5.5f});
            mainCollider->SetCenterOffset({0.0f, 2.3f, 0.0f});
            // 車体の重心と慣性を確定する。各タイヤの質量は独立したRigidbodyで扱う。
            m_pRigidbody->RefreshMassAndInertia();

            // 4輪を独立した物理オブジェクトとして作り、サスペンションへ渡す。
            // WHEELSと同じ順序（前右、後右、前左、後左）で設定する。
            // 自然長と取付位置を従来値から同じだけ延ばし、最大900 mmのストロークを収容する。
            const Data::SuspensionTuningProfile defaultTuning;

            const Component::Suspension::SettingsArray suspensionSettings = {
                CreateWheelSettings({1.8f, 1.6f, FRONT_AXLE_Z}, defaultTuning.front),
                CreateWheelSettings({1.8f, 1.6f, REAR_AXLE_Z}, defaultTuning.rear),
                CreateWheelSettings({-1.8f, 1.6f, FRONT_AXLE_Z}, defaultTuning.front),
                CreateWheelSettings({-1.8f, 1.6f, REAR_AXLE_Z}, defaultTuning.rear),
            };
            const Component::AntiRollSettings antiRollSettings {
                defaultTuning.antiRoll.frontStiffness,
                defaultTuning.antiRoll.rearStiffness,
                defaultTuning.antiRoll.maxForce,
            };

            Component::Suspension::WheelArray wheels {};
            for (std::size_t i = 0; i < m_wheels.size(); ++i)
            {
                m_wheels[i] = m_pScene->AddGameObject<Wheel>("Wheel_" + std::to_string(i), GetLayer());
                m_wheels[i]->Initialize();
                m_wheels[i]->GetCollider()->SetRadius(WHEEL_RADIUS);
                m_wheels[i]->GetCollider()->SetWidth(WHEEL_WIDTH);
                wheels[i] = m_wheels[i];
            }

            m_pSuspension = AddComponent<Component::Suspension>(wheels, suspensionSettings, antiRollSettings);

            //// トリガーの設定
            //mainCollider->onTriggerEnter = [this](my::observer_ptr<Game::Component::Collider> other)
            //{
            //    // 相手がトリガー（IsTrigger == true）でなければ無視
            //    if (!other->IsTrigger())
            //    {
            //        return;
            //    }

            //    // 相手の親オブジェクトを取得
            //    my::observer_ptr<GameObject> hitObject = other->owner();
            //    if (!hitObject)
            //    {
            //        return;
            //    }

            //    // 3. シーン内の Pole（カップ）をすべて取得
            //    std::vector<my::observer_ptr<Pole>> poles = FindAll<Pole>();

            //    // アドレス比較判定
            //    // 「当たった相手」が「Poleリストの中のどれか」と一致するか確認
            //    for (const auto& pole : poles)
            //    {
            //        if (hitObject == pole)
            //        {
            //            // 一致した = カップに当たった！
            //            this->m_state++;
            //            pole->Destroy();

            //            API::Audio().Play("GetSE01");

            //            // 見つかったのでループ終了
            //            return;
            //        }
            //    }
            //};
        }

        /// <summary>
        /// コンポーネントの終了処理
        /// </summary>
        void Car::Finalize()
        {
            // ジョイントを持つSuspensionを先に終了し、その後に車輪Actorを破棄する。
            GameObject::Finalize();
            for (auto& wheel : m_wheels)
            {
                if (wheel)
                {
                    wheel->Destroy();
                }
                wheel.reset();
            }
        }

        /// <summary>
        /// タイヤを有効にする
        /// </summary>
        void Car::OnEnable()
        {
            for (const auto& wheel : m_wheels)
            {
                if (wheel)
                {
                    wheel->Activation();
                }
            }
            GameObject::OnEnable();
        }

        /// <summary>
        /// タイヤを無効化する
        /// </summary>
        void Car::OnDisable()
        {
            GameObject::OnDisable();
            for (const auto& wheel : m_wheels)
            {
                if (wheel)
                {
                    wheel->Deactivation();
                }
            }
        }

        /// <summary>
        /// 更新
        /// </summary>
        void Car::Update()
        {
            m_moveState = State::IDLE;
            m_turnState = LeftRightState::IDLE;

            if (API::Input().IsKeyPress(VK_W))
            {
                m_moveState = State::FORWARD;
            }
            else if (API::Input().IsKeyPress(VK_S))
            {
                m_moveState = State::BACKWARD;
            }

            if (API::Input().IsKeyPress(VK_A))
            {
                m_turnState = LeftRightState::LEFT;
            }
            if (API::Input().IsKeyPress(VK_D))
            {
                m_turnState = LeftRightState::RIGHT;
            }

            if (API::Input().IsKeyTrigger(VK_O))
            {
                m_pRigidbody->SetPose({0.0f, 25.0f, 0.0f}, m_pTransform->GetRotationQuaternion());
                m_pRigidbody->SetVelocity(DSMath::Vector3::Zero);
                m_pRigidbody->SetAngularVelocity(DSMath::Vector3::Zero);
                m_appliedDriveForce = 0.0f;
                m_pSuspension->ResetWheelPoses();
            }

            GameObject::Update();
        }

        /// <summary>
        /// 後更新
        /// </summary>
        void Car::LateUpdate()
        {
            GameObject::LateUpdate();
            ApplyWheelTransforms();
        }

        /// <summary>
        /// タイヤに駆動力を加え、車体の横滑りを抑える
        /// </summary>
        void Car::FixedUpdate()
        {
            if (!m_pTransform || !m_pRigidbody || !m_pSuspension)
            {
                return;
            }

            const float dt = Utility::Timer::FIXED_DELTA_TIME;

            UpdateWheelSteering(dt);

            // ---------------------------------------------------------
            // アクセル / ブレーキ (W / S)
            // ---------------------------------------------------------
            constexpr float ENGINE_POWER            = 4000.0f;
            constexpr float BRAKE_FORCE             = 1600.0f;
            constexpr float DIRECTION_SWITCH_SPEED  = 0.3f;
            constexpr float DRIVE_FORCE_CHANGE_RATE = 8000.0f;
            const bool gameplayInputBlocked         = API::Input().IsGameplayInputBlocked();

            float driveDirection = 0.0f;
            if (!gameplayInputBlocked && m_moveState == State::FORWARD)
            {
                driveDirection = 1.0f;
            }
            else if (!gameplayInputBlocked && m_moveState == State::BACKWARD)
            {
                driveDirection = -1.0f;
            }

            // 入力と逆向きに走っている間は制動し、ほぼ停止してから駆動へ切り替える。
            const float forwardSpeed = m_pRigidbody->GetVelocity().Dot(m_pTransform->GetForward());
            const bool braking = driveDirection != 0.0f && forwardSpeed * driveDirection < -DIRECTION_SWITCH_SPEED;
            if (braking || driveDirection == 0.0f)
            {
                m_appliedDriveForce = 0.0f;
            }
            else
            {
                // 停止付近で入力が反転した場合も、以前の駆動力を持ち越さない。
                if (m_appliedDriveForce * driveDirection < 0.0f)
                {
                    m_appliedDriveForce = 0.0f;
                }
                const float targetForce = driveDirection * ENGINE_POWER;
                const float maxChange   = DRIVE_FORCE_CHANGE_RATE * dt;
                m_appliedDriveForce += std::clamp(targetForce - m_appliedDriveForce, -maxChange, maxChange);
            }

            constexpr float MAX_SPEED      = 25.0f;
            const auto bodyAngularVelocity = m_pRigidbody->GetAngularVelocity();

            // 総駆動力を車輪へ均等に配分する。
            for (const auto& wheel : m_wheels)
            {
                if (!wheel)
                {
                    continue;
                }

                if (braking)
                {
                    wheel->ApplyBrakeForce(BRAKE_FORCE / static_cast<float>(m_wheels.size()), dt, bodyAngularVelocity);
                }
                else
                {
                    wheel->ApplyDriveForce(m_appliedDriveForce / static_cast<float>(m_wheels.size()), MAX_SPEED);
                }
            }

            // ---------------------------------------------------------
            // 車の横滑りを抑える
            // ---------------------------------------------------------
            DSMath::Vector3 velocity = m_pRigidbody->GetVelocity();
            DSMath::Vector3 right    = m_pTransform->GetRight();

            // 内積を使って「横方向の速度成分」だけを取り出す
            float driftSpeed = velocity.Dot(right);

            // 横滑りを打ち消す力を加える
            // 横に滑っている速度の逆方向に力を加えることでグリップさせる
            constexpr float GRIP_FACTOR = 5000.0f;  // グリップ力の調整用定数

            DSMath::Vector3 frictionForce = -right * driftSpeed * GRIP_FACTOR;
            m_pRigidbody->AddForce(frictionForce);

            m_pSuspension->SetSteeringAngle(m_wheelSteeringAngle);

            GameObject::FixedUpdate();
        }

        /// <summary>
        /// タイヤノードのインデックスを取得する内部関数
        /// </summary>
        void Car::InitializeWheelNodes()
        {
            m_wheelNodeIndices.fill(INVALID_NODE_INDEX);

            if (!m_pMeshRenderer)
            {
                return;
            }

            for (std::size_t i = 0; i < WHEELS.size(); ++i)
            {
                const auto nodeIndex = m_pMeshRenderer->FindNodeIndex(WHEELS[i].nodeName);

                if (!nodeIndex)
                {
                    std::cout << "タイヤのノードが見つかりません: " << WHEELS[i].nodeName << std::endl;
                    continue;
                }

                const auto initial = m_pMeshRenderer->GetNodeInitialModelMatrix(*nodeIndex);
                const auto bounds  = m_pMeshRenderer->GetNodeLocalBounds(*nodeIndex);
                if (!initial || !bounds)
                {
                    continue;
                }

                m_wheelNodeIndices[i] = *nodeIndex;
                m_wheelMeshToBody[i]  = *initial * DSMath::Matrix::CreateScale(MODEL_SCALE);
                // モデルの原点ではなく、タイヤ形状の中心を物理車輪の中心に合わせる。
                m_wheelMeshToBody[i].Translation(
                    -DSMath::Vector3::TransformNormal(bounds->center, m_wheelMeshToBody[i]));
                m_pMeshRenderer->SetNodeLocalMatrix(*nodeIndex, DSMath::Matrix::Identity);
            }
        }

        /// <summary>
        /// 左右の旋回入力に合わせて前輪のステアリング角を更新する　内部関数
        /// </summary>
        /// <param name="deltaTime">固定更新間隔</param>
        void Car::UpdateWheelSteering(float deltaTime)
        {
            if (!m_pTransform || !m_pRigidbody || !std::isfinite(deltaTime) || deltaTime <= 0.0f)
            {
                return;
            }

            const auto bodyUp   = m_pTransform->GetUp();
            const auto velocity = m_pRigidbody->GetVelocity();
            const float speed   = (velocity - bodyUp * velocity.Dot(bodyUp)).Length();
            if (!std::isfinite(speed))
            {
                return;
            }
            const float speedRatio =
                std::clamp((speed - STEERING_FADE_START_SPEED) / (STEERING_FADE_END_SPEED - STEERING_FADE_START_SPEED),
                           0.0f,
                           1.0f);
            const float maxAngle = DirectX::XMConvertToRadians(
                LOW_SPEED_STEERING_DEGREES + (HIGH_SPEED_STEERING_DEGREES - LOW_SPEED_STEERING_DEGREES) * speedRatio);
            const bool inputBlocked = API::Input().IsGameplayInputBlocked();

            float targetAngle = 0.0f;

            if (!inputBlocked && m_turnState == LeftRightState::LEFT)
            {
                targetAngle = -maxAngle;
            }
            else if (!inputBlocked && m_turnState == LeftRightState::RIGHT)
            {
                targetAngle = maxAngle;
            }

            const float steeringSpeed =
                DirectX::XMConvertToRadians(targetAngle == 0.0f ? STEERING_RETURN_DEGREES : STEERING_SPEED_DEGREES);
            const float maxAngleChange  = steeringSpeed * deltaTime;
            const float angleDifference = targetAngle - m_wheelSteeringAngle;

            m_wheelSteeringAngle += std::clamp(angleDifference, -maxAngleChange, maxAngleChange);
        }

        /// <summary>
        /// タイヤノードを独立した物理車輪の位置・回転へ同期する内部関数
        /// </summary>
        void Car::ApplyWheelTransforms()
        {
            if (!m_pMeshRenderer)
            {
                return;
            }
            for (std::size_t i = 0; i < m_wheels.size(); ++i)
            {
                if (!m_wheels[i] || m_wheelNodeIndices[i] == INVALID_NODE_INDEX)
                {
                    continue;
                }
                m_pMeshRenderer->SetNodeWorldMatrix(
                    m_wheelNodeIndices[i],
                    m_wheelMeshToBody[i] * m_wheels[i]->GetTransform()->GetWorldMatrix(false));
            }
        }
    }  // namespace Object
}  // namespace Game
