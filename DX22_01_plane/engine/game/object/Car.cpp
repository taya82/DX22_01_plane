//インクルード=================================================
#include "Car.h"

#include <algorithm>
#include <string_view>

#include "Engine/Game/Component/CarAudio.h"
#include "Engine/Game/Component/CarBodyCollider.h"
#include "Engine/Game/Component/CarComponent.h"
#include "Engine/Game/Component/CarController.h"
#include "Engine/Game/Component/CarDrive.h"
#include "Engine/Game/Component/CarLight.h"
#include "Engine/Game/Component/CarShake.h"
#include "Engine/Game/Component/MeshRenderer.h"
#include "Engine/Game/Component/Rigidbody.h"
#include "Engine/Game/Component/SandDustEmitter.h"
#include "Engine/Game/Component/SandDustRenderer.h"
#include "Engine/Game/Component/Suspension.h"
#include "Engine/Game/Component/TireTrackEmitter.h"
#include "Engine/Game/Component/Transform.h"
#include "Engine/Game/Component/Wheel.h"
#include "Engine/Game/Component/WheelVisual.h"
#include "Engine/Game/Debug/GameProfiler.h"

// API
#include "Engine/API/TimerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        namespace
        {
            constexpr float MODEL_SCALE = 0.0005f;  // モデルのスケール

            // 開発側の横速度補正 [0, 1]。0=補正なし、1=全除去。
            // 接地輪の値を荷重で平均して車体に1回適用する。中間値は60Hzでの除去割合。
            constexpr float LATERAL_CORRECTION = 0.3f;

            // 車輪の名前（前右、後右、前左、後左）
            constexpr std::array<std::string_view, Car::WHEEL_COUNT> WHEEL_NAMES = {"Front Right", "Rear Right", "Front Left", "Rear Left"};
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="layer">レイヤー</param>
        /// <param name="scene">所属しているシーン</param>
        /// <param name="startPosition">開始位置</param>
        /// <param name="startYaw">開始時の車の向き（度）</param>
        Car::Car(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene, const DSMath::Vector3& startPosition, float startYaw) :
            ModelObject(layer, scene),
            m_startPosition(startPosition),
            m_startYaw(startYaw),
            m_pRigidbody(nullptr),
            m_suspensions {},
            m_wheels {},
            m_pCarController(nullptr),
            m_pCarDrive(nullptr)
        {}

        /// <summary>
        /// 車体と足回りを準備してから、操作・駆動と演出のコンポーネントを追加する。
        /// </summary>
        void Car::OnAwake()
        {
            ModelObject::OnAwake();

            InitializeTransformAndRenderer();
            InitializeBodyPhysics();
            InitializeWheels();

            m_pCarController = AddComponent<Component::CarController>();
            m_pCarDrive      = AddComponent<Component::CarDrive>();

            InitializeEffects();
        }

        /// <summary>
        /// 車体に所有させたコンポーネントを終了する。
        /// </summary>
        void Car::OnDestroy()
        {
            Deactivation();
            m_pCarDrive.reset();
            m_pCarController.reset();
            m_wheels.fill(nullptr);
            m_suspensions.fill(nullptr);
            m_pRigidbody.reset();
            ModelObject::OnDestroy();
        }

        /// <summary>
        /// 無効化時に駆動力と操舵角をリセットする。
        /// </summary>
        void Car::OnDisable()
        {
            ResetDriveAndSteering();
        }

        /// <summary>
        /// 車体モデルの設定後に、車両コンポーネントへモデルの変更を通知する。
        /// </summary>
        void Car::OnModelChanged()
        {
            for (auto component : FindComponents<Component::CarComponent>())
            {
                component->OnVehicleModelChanged();
            }
        }

        /// <summary>
        /// 更新
        /// </summary>
        void Car::Update()
        {
            GAME_PROFILE_SET(grounded, CountGroundedWheels());

            GameObject::Update();
        }

        /// <summary>
        /// 車輪に駆動力を加える
        /// </summary>
        void Car::FixedUpdate()
        {
            if (!m_pTransform || !m_pRigidbody || !m_pRigidbody->IsActiveInHierarchy() || !m_pCarController || !m_pCarDrive || !AreWheelsReady())
            {
                // コンポーネントの固定更新を飛ばすため、次回に速度差を持ち越さない。
                if (auto shake = FindComponent<Component::CarShake>())
                {
                    shake->ResetShake();
                }
                return;
            }

            const float dt = Utility::Timer::FIXED_DELTA_TIME;

            // 駆動力と接地判定に使う走行状態と操舵角を先に更新する。
            const auto velocity      = m_pRigidbody->GetVelocity();
            const float forwardSpeed = velocity.Dot(m_pTransform->GetForward());
            const auto previousState = m_pCarController->GetDriveState();
            const auto currentState  = m_pCarController->UpdateControls(forwardSpeed, dt);
            if (currentState != previousState)
            {
                m_pCarDrive->OnDriveStateChanged(currentState, velocity.LengthSquared());
            }

            // 車両全体の駆動力と制動力を配分し、各輪の操舵角を設定する。
            const auto forces         = m_pCarDrive->UpdateDriveForces(currentState, forwardSpeed, AreControlsEnabled(), dt);
            const auto steeringAngles = Math::CarSteering::CalculateSteeringAngles(GetWheelSteeringAngle());
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                m_wheels[i]->SetDriveForces(forces.driveForce / WHEEL_COUNT, forces.brakeForce / WHEEL_COUNT, forces.speedLimit);
                m_wheels[i]->SetSteeringAngle(steeringAngles[i]);
            }

            FixedUpdateComponentsAndApplyAntiRoll();
            const bool grounded = CountGroundedWheels() > 0;

            // 発進補助を含む駆動力は、各輪の回転と接地摩擦を通じて車体に伝える。
            const float assistAcceleration =
                m_pCarDrive->CalculateLaunchAssistAcceleration(currentState, *m_pRigidbody, grounded, forces.speedLimit, dt);
            Component::Wheel::SimulateVehicle(m_wheels, dt, assistAcceleration);

#ifdef _DEBUG
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                m_suspensions[i]->RecordTelemetry();
            }
#endif

            // 全ての車輪が接地していない場合、重力を強めることで落下速度を増す。
            if (!grounded)
            {
                constexpr float AIR_GRAVITY_SCALE = 1.4f;
                m_pRigidbody->AddForce(DSMath::Vector3(0.0f, -9.81f * (AIR_GRAVITY_SCALE - 1.0f), 0.0f), Component::ForceMode::ACCELERATION);
            }
        }

        /// <summary>
        /// 車をスタート位置に戻す
        /// </summary>
        void Car::ResetVehiclePose()
        {
            ResetVehiclePose(m_startPosition, m_startYaw);
        }

        /// <summary>
        /// 車体を指定地点に戻し、移動前の速度と足回りの状態をリセットする
        /// </summary>
        /// <param name="position">復帰位置</param>
        /// <param name="yaw">復帰時の車の向き（度）</param>
        void Car::ResetVehiclePose(const DSMath::Vector3& position, float yaw)
        {
            if (!m_pTransform || !m_pRigidbody || !AreWheelsReady())
            {
                return;
            }

            const auto rotation = DSMath::Quaternion::CreateFromAxisAngle(DSMath::Vector3::UnitY, DirectX::XMConvertToRadians(yaw));
            m_pRigidbody->SetPose(position, rotation);
            m_pRigidbody->SetVelocity(DSMath::Vector3::Zero);
            m_pRigidbody->SetAngularVelocity(DSMath::Vector3::Zero);

            ResetWheelCommands();
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                m_suspensions[i]->ResetState();
                m_wheels[i]->ResetState();
            }

            NotifyVehicleReset();
        }

        /// <summary>
        /// 前後輪のUI設定を4つのサスペンションへ配る
        /// </summary>
        /// <param name="profile">適応するサスペンションチューニングプロファイル</param>
        void Car::ApplyTuningProfile(const Data::SuspensionTuningProfile& profile)
        {
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                if (!m_suspensions[i])
                {
                    continue;
                }
                const bool front = i == 0 || i == 2;
                m_suspensions[i]->ApplyTuning(front ? profile.front : profile.rear);
            }
        }

        /// <summary>
        /// 接地している車輪の数をカウントする
        /// </summary>
        /// <returns>接地している車輪の数</returns>
        std::size_t Car::CountGroundedWheels() const
        {
            return static_cast<std::size_t>(std::count_if(m_suspensions.begin(),
                                                          m_suspensions.end(),
                                                          [](const auto& suspension)
                                                          {
                                                              return suspension && suspension->IsActiveInHierarchy()
                                                                     && suspension->GetState().grounded;
                                                          }));
        }

        /// <summary>
        /// 平面速度（メートル/秒）を計算する
        /// </summary>
        /// <returns>平面速度（メートル/秒）</returns>
        float Car::CalculatePlanarSpeedMps() const
        {
            if (!m_pTransform || !m_pRigidbody)
            {
                return 0.0f;
            }

            const auto bodyUp   = m_pTransform->GetUp();
            const auto velocity = m_pRigidbody->GetVelocity();
            return (velocity - bodyUp * velocity.Dot(bodyUp)).Length();
        }

        /// <summary>
        /// 車体の物理更新とは独立した操作の有効状態を返す。
        /// </summary>
        /// <returns>操作を受け付ける場合はtrue</returns>
        bool Car::AreControlsEnabled() const
        {
            return m_pCarController && m_pCarController->IsActive();
        }

        /// <summary>
        /// 直近の物理ステップで決定した走行状態を返す。
        /// </summary>
        /// <returns>車両の駆動・制動状態</returns>
        State::DriveState Car::GetDriveState() const
        {
            return m_pCarController ? m_pCarController->GetDriveState() : State::DriveState::Coasting;
        }

        /// <summary>
        /// 前進・後退の入力方向を返す。
        /// </summary>
        /// <returns>プレイヤーが指定した駆動方向</returns>
        State::DriveInput Car::GetDriveInput() const
        {
            return m_pCarController ? m_pCarController->GetDriveInput() : State::DriveInput::None;
        }

        /// <summary>
        /// 操舵入力に合わせて補間した内側前輪の操舵角を返す。
        /// </summary>
        /// <returns>物理用の内側前輪の操舵角 [rad]</returns>
        float Car::GetWheelSteeringAngle() const
        {
            return m_pCarController ? m_pCarController->GetWheelSteeringAngle() : 0.0f;
        }

        /// <summary>
        /// 演出中は車輪の物理更新を続けたまま、駆動入力を解除してブレーキをかける。
        /// </summary>
        /// <param name="enabled">制御を有効にするかどうか</param>
        void Car::SetControlsEnabled(bool enabled)
        {
            if (!m_pCarController)
            {
                return;
            }

            if (enabled)
            {
                m_pCarController->Activation();
            }
            else
            {
                m_pCarController->Deactivation();
                ResetDriveAndSteering();
            }
        }

        /// <summary>
        /// 全ての車輪が準備完了しているかどうかを確認する内部関数
        /// </summary>
        /// <returns>全ての車輪が準備完了している場合はtrue、それ以外の場合はfalse</returns>
        bool Car::AreWheelsReady() const
        {
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                if (!m_suspensions[i] || !m_wheels[i] || !m_wheels[i]->IsReady())
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>
        /// 車輪のシミュレーション前に全コンポーネントを固定更新し、前後の車軸にアンチロールを適用する。
        /// </summary>
        void Car::FixedUpdateComponentsAndApplyAntiRoll()
        {
            // 全SuspensionのFixedUpdateで、同じステップの接地・ばね・減衰を計算する。
            // Wheelはここでは力を加えないため、コンポーネントの追加順に依存しない。
            GameObject::FixedUpdate();

            // 車軸ごとに1回、Suspension内で左右の支持力を補正する。
            m_suspensions[2]->ApplyAntiRoll(*m_suspensions[0]);
            m_suspensions[3]->ApplyAntiRoll(*m_suspensions[1]);
        }

        /// <summary>
        /// サスペンションのチューニング情報を取得する
        /// </summary>
        /// <returns>収集したサスペンションチューニングプロファイル</returns>
        Data::SuspensionTuningProfile Car::GetTuningProfile() const
        {
            Data::SuspensionTuningProfile profile;
            if (m_suspensions[0])
            {
                profile.front = m_suspensions[0]->GetTuning();
            }
            if (m_suspensions[1])
            {
                profile.rear = m_suspensions[1]->GetTuning();
            }
            return profile;
        }

        /// <summary>
        /// 車両の初期姿勢とモデルの描画設定を反映する。
        /// </summary>
        void Car::InitializeTransformAndRenderer()
        {
            m_pTransform->SetPosition(m_startPosition);
            m_pTransform->SetRotation(0.0f, m_startYaw, 0.0f);
            m_pTransform->SetScale(MODEL_SCALE, MODEL_SCALE, MODEL_SCALE);

            if (auto renderer = GetModelRenderer())
            {
                renderer->SetReceiveShadow(false);
#if defined(ENABLE_PROFILER)
                renderer->SetGPUProfilePass(Game::Debug::GameProfiler::GetItems().car);
#endif
            }
        }

        /// <summary>
        /// 車体の剛体とコライダーを設定し、車輪を追加する前に重心と慣性を確定する。
        /// </summary>
        void Car::InitializeBodyPhysics()
        {
            m_pRigidbody = AddComponent<Component::Rigidbody>();
            m_pRigidbody->SetMass(250.0f);
            m_pRigidbody->SetDrag(0.1f);  // 空気抵抗と転がり抵抗
            m_pRigidbody->SetUseGravity(true);
            m_pRigidbody->SetSolverIterations(32, 8);
            m_pRigidbody->SetMaxDepenetrationVelocity(3.0f);  // めり込み時の急な押し戻しを抑える [m/s]
            m_pRigidbody->SetUseSpeculativeCCD(true);

            // 坂や段差に引っかかりにくいよう、前後の下端を斜めにした形状を使う。
            auto collider = AddComponent<Component::CarBodyCollider>();
            collider->SetCenterOffset({0.0f, 1.9f, 0.0f});
            collider->SetRestitution(0.0f);

            // 検索専用のタイヤ形状は慣性の計算から除き、重心を下げて制動時の前転を抑える。
            m_pRigidbody->RefreshMassAndInertia();
            m_pRigidbody->SetCenterOfMassOffset({0.0f, -0.8f, 0.0f});
        }

        /// <summary>
        /// 各車輪を取り付け、対応するサスペンションを同じ添字で保持する。
        /// </summary>
        void Car::InitializeWheels()
        {
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                const bool isFront = i == 0 || i == 2;

                Component::WheelSettings settings;
                settings.mountPosition     = Math::CarSteering::WHEEL_POSITIONS[i];
                settings.lateralCorrection = LATERAL_CORRECTION;

                m_wheels[i]      = AddComponent<Component::Wheel>(WHEEL_NAMES[i], isFront, settings);
                m_suspensions[i] = m_wheels[i]->GetSuspension();
            }
        }

        /// <summary>
        /// 車両の走行状態に連動する描画・揺れ・音のコンポーネントを追加する。
        /// </summary>
        void Car::InitializeEffects()
        {
            // 砂煙
            if (auto renderer = AddComponent<Component::SandDustRenderer>())
            {
                if (auto emitter = AddComponent<Component::SandDustEmitter>(renderer))
                {
                    emitter->SetOwnerCar(my::observer_ptr<Car>(this));
                }
            }

            // タイヤ跡
            if (auto tracks = AddComponent<Component::TireTrackEmitter>())
            {
                tracks->SetOwnerCar(my::observer_ptr<Car>(this));
            }

            // 車両の演出
            AddComponent<Component::WheelVisual>();
            AddComponent<Component::CarLight>();
            AddComponent<Component::CarShake>();
            AddComponent<Component::CarAudio>();
        }

        /// <summary>
        /// 車体と全輪の状態を初期化した後に、車両コンポーネントへ再配置を通知する。
        /// </summary>
        void Car::NotifyVehicleReset()
        {
            for (auto component : FindComponents<Component::CarComponent>())
            {
                component->OnVehicleReset();
            }
        }

        /// <summary>
        /// 操作の無効化時は車両を再配置せず、駆動力と操舵角だけをリセットする。
        /// </summary>
        void Car::ResetDriveAndSteering()
        {
            if (m_pCarDrive)
            {
                m_pCarDrive->ResetState();
            }
            if (auto visual = FindComponent<Component::WheelVisual>())
            {
                visual->ResetVisualSteering();
            }
            ResetWheelCommands();
        }

        /// <summary>
        /// 各車輪に設定した操舵角と駆動・制動の指示を解除する。
        /// </summary>
        void Car::ResetWheelCommands()
        {
            for (const auto& wheel : m_wheels)
            {
                if (!wheel)
                {
                    continue;
                }
                wheel->SetSteeringAngle(0.0f);
                wheel->SetDriveForces(0.0f, 0.0f, 25.0f);
            }
        }
    }  // namespace Object
}  // namespace Game
