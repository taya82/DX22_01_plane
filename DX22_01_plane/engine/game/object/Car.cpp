//インクルード=================================================
#include "Car.h"
#include "Engine/System/Debug/Profiler.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

#include "Engine/Game/Component/CarAudio.h"
#include "Engine/Game/Component/CarBodyCollider.h"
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

// API
#include "Engine/API/InputManagerAPI.h"
#include "Engine/API/SceneManagerAPI.h"
#include "Engine/API/TimerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        namespace
        {
            // モデル内の車輪ノード（前右、後右、前左、後左）
            const Component::WheelVisual::NodeNames WHEEL_NODE_NAMES = {
                "obj_103",
                "obj_2",
                "obj_104",
                "obj_0",
            };

            // アームの根元に原点を設定したノード（前右、後右、前左、後左）
            const Component::WheelVisual::NodeNames ARM_NODE_NAMES = {
                "obj_5",
                "obj_3",
                "obj_4",
                "obj_1",
            };

            constexpr float MODEL_SCALE = 0.0005f;  // モデルのスケール

            constexpr float STEERING_RESPONSE        = 11.0f;  // 臨界減衰の応答係数 [1/s]
            constexpr float STEERING_RETURN_RESPONSE = 13.5f;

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
            m_pWheelVisual(nullptr),
            m_pCarLight(nullptr),
            m_pCarAudio(nullptr),
            m_controlInput {},
            m_driveState {},
            m_pCarDrive(nullptr),
            m_wheelSteeringAngle(0.0f),
            m_steeringAngularSpeed(0.0f)
        {}

        /// <summary>
        /// コンポーネントの追加と初期化
        /// </summary>
        void Car::OnAwake()
        {
            ModelObject::OnAwake();

            m_pTransform->SetPosition(m_startPosition);
            m_pTransform->SetRotation(0.0f, m_startYaw, 0.0f);
            m_pTransform->SetScale(MODEL_SCALE, MODEL_SCALE, MODEL_SCALE);

            if (auto renderer = GetModelRenderer())
            {
                renderer->SetReceiveShadow(false);
#if defined(ENABLE_PROFILER)
                renderer->SetGPUProfilePass(System::Debug::Profiler::GPU::Car);
#endif
            }

            // Rigidbody (物理) 追加
            m_pRigidbody = AddComponent<Component::Rigidbody>();
            m_pRigidbody->SetMass(250.0f);
            m_pRigidbody->SetDrag(0.1f);  // 空気抵抗+転がり抵抗（調整が必要）
            m_pRigidbody->SetUseGravity(true);
            m_pRigidbody->SetSolverIterations(32, 8);
            m_pRigidbody->SetMaxDepenetrationVelocity(3.0f);  // めり込み時の急な押し戻しを抑える [m/s]
            m_pRigidbody->SetUseSpeculativeCCD(true);

            // 坂や段差に引っかかりにくいよう、前後の下端を斜めにした車体の当たり判定を追加
            my::observer_ptr<Component::CarBodyCollider> mainCollider = AddComponent<Component::CarBodyCollider>();
            mainCollider->SetCenterOffset({0.0f, 1.9f, 0.0f});
            mainCollider->SetRestitution(0.0f);  // 反発係数
            // 車体の重心と慣性を確定する。検索専用のタイヤ形状は計算対象に含めない。
            m_pRigidbody->RefreshMassAndInertia();

            // 重心専用の調整 [m]。Yを負にすると重心が下がり、制動時の前転を抑えやすくなる。
            m_pRigidbody->SetCenterOfMassOffset({0.0f, -0.8f, 0.0f});

            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                const bool isFront = i == 0 || i == 2;

                Component::WheelSettings settings;
                settings.mountPosition     = Math::CarSteering::WHEEL_POSITIONS[i];
                settings.lateralCorrection = LATERAL_CORRECTION;

                // 車輪コンポーネントを追加と初期化
                m_wheels[i] = AddComponent<Component::Wheel>(WHEEL_NAMES[i], isFront, settings);

                // サスペンションコンポーネントを保存
                m_suspensions[i] = m_wheels[i]->GetSuspension();
            }

            m_pWheelVisual = AddComponent<Component::WheelVisual>(m_wheels, MODEL_SCALE, WHEEL_NODE_NAMES, ARM_NODE_NAMES);
            m_pCarLight    = AddComponent<Component::CarLight>();
            m_pCarAudio    = AddComponent<Component::CarAudio>();
            m_pCarDrive    = AddComponent<Component::CarDrive>();
            AddComponent<Component::CarShake>();

            // FixedUpdateは追加順に呼ばれる。既存の粒子を更新してから新しい粒子を発生させる。
            if (auto renderer = AddComponent<Component::SandDustRenderer>())
            {
                if (auto emitter = AddComponent<Component::SandDustEmitter>(renderer))
                {
                    emitter->SetOwnerCar(my::observer_ptr<Car>(this));
                }
            }

            if (auto tracks = AddComponent<Component::TireTrackEmitter>())
            {
                tracks->SetOwnerCar(my::observer_ptr<Car>(this));
            }
        }

        /// <summary>
        /// 車体に所有させたコンポーネントを終了する。
        /// </summary>
        void Car::OnDestroy()
        {
            Deactivation();
            m_pCarDrive.reset();
            m_pCarAudio.reset();
            m_pCarLight.reset();
            m_pWheelVisual.reset();
            m_wheels.fill(nullptr);
            m_suspensions.fill(nullptr);
            m_pRigidbody.reset();
            ModelObject::OnDestroy();
        }

        /// <summary>
        /// 無効化時に入力と駆動状態をリセットする。
        /// </summary>
        void Car::OnDisable()
        {
            if (m_pCarAudio && m_pCarAudio->AreDrivingSoundsActive())
            {
                MuteDrivingSounds();
            }
            ResetControls();
        }

        /// <summary>
        /// 車体モデルの設定後に、車輪とアーム、テールランプのノードを取得し直す
        /// </summary>
        void Car::OnModelChanged()
        {
            if (m_pWheelVisual)
            {
                m_pWheelVisual->RefreshModelNodes();
            }

            if (m_pCarLight)
            {
                m_pCarLight->RefreshModelNodes();
                UpdateTailLamps();
            }
        }

        /// <summary>
        /// 更新
        /// </summary>
        void Car::Update()
        {
            PROFILE_COUNT(grounded = static_cast<int>(CountGroundedWheels()));
            ReadControlInput();

            GameObject::Update();
        }

        /// <summary>
        /// 車輪に駆動力を加える
        /// </summary>
        void Car::FixedUpdate()
        {
            if (!m_pTransform || !m_pRigidbody || !m_pRigidbody->IsActiveInHierarchy() || !m_pCarDrive || !AreWheelsReady())
            {
                // コンポーネントの固定更新を飛ばすため、次回に速度差を持ち越さない。
                if (auto shake = FindComponent<Component::CarShake>())
                {
                    shake->ResetShake();
                }
                return;
            }

            const float dt = Utility::Timer::FIXED_DELTA_TIME;

            // Update後にUIが入力を遮断した場合も、この物理ステップから無入力にする。
            const ControlInput input = !m_controlsEnabled || API::Input().IsGameplayInputBlocked() ? ControlInput {} : m_controlInput;

            const auto velocity      = m_pRigidbody->GetVelocity();
            const float forwardSpeed = velocity.Dot(m_pTransform->GetForward());
            const auto previousState = m_driveState.GetState();
            m_driveState.Update(input.drive, forwardSpeed);

            // 制動中は入力方向によってブレーキランプの点灯条件が変わる。
            const auto currentState = m_driveState.GetState();
            if (currentState != previousState || currentState == State::CarDriveState::State::Braking)
            {
                UpdateTailLamps();
            }

            if (currentState != previousState)
            {
                m_pCarDrive->OnDriveStateChanged(currentState, velocity.LengthSquared());
            }

            // 駆動力とステアリング角を更新する
            const auto forces = m_pCarDrive->UpdateDriveForces(currentState, forwardSpeed, m_controlsEnabled, dt);
            UpdateWheelSteering(input.steering, dt);

            // 接地判定と摩擦力には、操舵入力から求めた舵角を使用する。
            const auto steeringAngles = Math::CarSteering::CalculateSteeringAngles(m_wheelSteeringAngle);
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

            if (m_controlsEnabled && !API::Scene().GetTransitionLoadHandle().pStatus)
            {
                UpdateDrivingSounds(dt, true);
            }

#ifdef _DEBUG
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                m_suspensions[i]->RecordTelemetry();
            }
#endif

            if (m_pWheelVisual)
            {
                const float yawRate = m_pRigidbody->GetAngularVelocity().Dot(m_pTransform->GetUp());
                m_pWheelVisual->UpdateVisualSteering(m_wheelSteeringAngle, forwardSpeed, yawRate, grounded, dt);
            }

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
            ResetControls();
            if (m_pCarAudio)
            {
                m_pCarAudio->ResetDrivingSounds();
            }
            if (auto shake = FindComponent<Component::CarShake>())
            {
                shake->ResetShake();
            }
            if (auto dust = FindComponent<Component::SandDustEmitter>())
            {
                dust->ResetWheelHistory();
            }
            if (!m_pTransform || !m_pRigidbody || !AreWheelsReady())
            {
                return;
            }
            const auto rotation = DSMath::Quaternion::CreateFromAxisAngle(DSMath::Vector3::UnitY, DirectX::XMConvertToRadians(yaw));
            m_pRigidbody->SetPose(position, rotation);
            m_pRigidbody->SetVelocity(DSMath::Vector3::Zero);
            m_pRigidbody->SetAngularVelocity(DSMath::Vector3::Zero);
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                m_suspensions[i]->ResetState();
                m_wheels[i]->ResetState();
            }
        }

        /// <summary>
        /// 待機中から走行音を再生する。
        /// </summary>
        void Car::StartDrivingSounds()
        {
            if (m_pCarAudio)
            {
                m_pCarAudio->StartDrivingSounds();
            }
        }

        /// <summary>
        /// 走行音をフェードアウトする。
        /// </summary>
        /// <param name="seconds">フェード時間 [秒]</param>
        void Car::FadeOutDrivingSounds(float seconds)
        {
            if (m_pCarAudio)
            {
                m_pCarAudio->FadeOutDrivingSounds(seconds);
            }
        }

        /// <summary>
        /// ポーズ中の走行音を消音する。
        /// </summary>
        void Car::MuteDrivingSounds()
        {
            Component::CarAudio::MuteDrivingSounds();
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
        /// 演出中は車輪の物理更新を続けたまま、駆動入力を解除してブレーキをかける
        /// </summary>
        /// <param name="enabled">制御を有効にするかどうか</param>
        void Car::SetControlsEnabled(bool enabled)
        {
            m_controlsEnabled = enabled;
            if (!enabled)
            {
                ResetControls();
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
        /// 車輪のシミュレーション後に走行音を更新する。
        /// </summary>
        /// <param name="deltaTime">固定更新間隔（秒）</param>
        /// <param name="useLaunchDust">砂煙の発生に発進音を合わせるか</param>
        void Car::UpdateDrivingSounds(float deltaTime, bool useLaunchDust)
        {
            if (m_pCarAudio)
            {
                m_pCarAudio->UpdateDrivingSounds(*this, deltaTime, useLaunchDust);
            }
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
        /// 操舵入力から内側前輪の目標角度を求め、舵角を滑らかに更新する
        /// </summary>
        /// <param name="steeringInput">左=-1、中央=0、右=1の操舵入力</param>
        /// <param name="deltaTime">固定更新間隔（秒）</param>
        void Car::UpdateWheelSteering(float steeringInput, float deltaTime)
        {
            if (!std::isfinite(steeringInput) || !std::isfinite(deltaTime) || deltaTime <= 0.0f)
            {
                return;
            }

            const float targetAngle = std::clamp(steeringInput, -1.0f, 1.0f) * DirectX::XMConvertToRadians(Math::CarSteering::MAX_STEERING_DEGREES);

            // 臨界減衰の解析解で角度と角速度を更新し、切り返しでも角速度を連続させる。
            const float response   = targetAngle == 0.0f ? STEERING_RETURN_RESPONSE : STEERING_RESPONSE;
            const float offset     = m_wheelSteeringAngle - targetAngle;
            const float slope      = m_steeringAngularSpeed + response * offset;
            const float decay      = std::exp(-response * deltaTime);
            m_wheelSteeringAngle   = targetAngle + (offset + slope * deltaTime) * decay;
            m_steeringAngularSpeed = (m_steeringAngularSpeed - response * slope * deltaTime) * decay;
        }

        /// <summary>
        /// 操作入力を収集する内部関数
        /// </summary>
        void Car::ReadControlInput()
        {
            m_controlInput = {};
            if (!m_controlsEnabled || API::Input().IsGameplayInputBlocked())
            {
                return;
            }

            // トリガーはW/S相当の入力として扱う（押し込み量による駆動力調整はしない）。
            constexpr float TRIGGER_THRESHOLD = 0.12f;
            constexpr float STICK_DEAD_ZONE   = 0.2f;
            auto& input                       = API::Input();

            const bool forward = input.IsKeyPress(VK_W) || input.IsRightTrigger() > TRIGGER_THRESHOLD;
            const bool reverse = input.IsKeyPress(VK_S) || input.IsLeftTrigger() > TRIGGER_THRESHOLD;

            // 前進と後退の同時入力では、従来のW/Sと同じく前進を優先する。
            if (forward)
            {
                m_controlInput.drive = State::CarDriveState::Input::Forward;
            }
            else if (reverse)
            {
                m_controlInput.drive = State::CarDriveState::Input::Reverse;
            }

            // キーボード操作を優先し、D/Aが押されていないときは左スティックを使う。
            if (input.IsKeyPress(VK_D))
            {
                m_controlInput.steering = 1.0f;
            }
            else if (input.IsKeyPress(VK_A))
            {
                m_controlInput.steering = -1.0f;
            }
            else
            {
                const float stickX    = std::clamp(input.IsLeftAnalogStick().x, -1.0f, 1.0f);
                const float magnitude = std::abs(stickX);
                if (magnitude > STICK_DEAD_ZONE)
                {
                    // デッドゾーンの境界を0、最大入力を1として連続的に変換する。
                    m_controlInput.steering = std::copysign((magnitude - STICK_DEAD_ZONE) / (1.0f - STICK_DEAD_ZONE), stickX);
                }
            }
        }

        /// <summary>
        /// 走行状態と入力方向をテールランプに反映する。
        /// </summary>
        void Car::UpdateTailLamps()
        {
            if (m_pCarLight)
            {
                m_pCarLight->UpdateTailLamps(GetDriveState(), m_controlInput.drive);
            }
        }

        /// <summary>
        /// 入力と各Wheelの駆動・操舵指示をリセットする。
        /// </summary>
        void Car::ResetControls()
        {
            m_controlInput = {};
            m_driveState.Reset();
            UpdateTailLamps();

            if (m_pCarDrive)
            {
                m_pCarDrive->ResetState();
            }
            m_wheelSteeringAngle   = 0.0f;
            m_steeringAngularSpeed = 0.0f;
            if (m_pCarAudio)
            {
                m_pCarAudio->ResetLaunchSoundCooldown();
            }
            if (m_pWheelVisual)
            {
                m_pWheelVisual->ResetVisualSteering();
            }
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
