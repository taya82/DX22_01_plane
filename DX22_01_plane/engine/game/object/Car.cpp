//インクルード=================================================
#include "Car.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

#include "Engine/Game/Component/BoxCollider.h"
#include "Engine/Game/Component/MeshRenderer.h"
#include "Engine/Game/Component/Rigidbody.h"
#include "Engine/Game/Component/SandDustRenderer.h"
#include "Engine/Game/Component/Suspension.h"
#include "Engine/Game/Component/Transform.h"
#include "Engine/Game/Component/Wheel.h"
#include "Engine/Game/Component/WheelVisual.h"
#include "Engine/Graphics/Assets/Material.h"

// API
#include "Engine/API/AudioManagerAPI.h"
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
            constexpr std::array<const char*, 4> DRIVING_LOOPS = {"EngineIdleSE", "EngineDriveSE", "SandRollSE", "WindSpeedSE"};
            constexpr float IDLE_VOLUME      = 0.40f;
            constexpr float DRIVE_VOLUME     = 0.44f;
            constexpr float SAND_ROLL_VOLUME = 0.19f;
            constexpr float WIND_MAX_VOLUME  = 0.28f;
            constexpr float WIND_START_SPEED = 60.0f / 3.6f;   // 風切りが聞こえ始める車速 [m/s]
            constexpr float FULL_SOUND_SPEED = 240.0f / 3.6f;  // 速度計の上限 [m/s]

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

            // テールランプのノードと走行状態ごとの発光色
            constexpr std::array<std::string_view, 2> TAIL_LAMP_NODE_NAMES = {"obj_121", "obj_125"};
            constexpr DSMath::Vector4 BRAKE_LAMP_COLOR {1.0f, 0.0f, 0.0f, 1.0f};
            constexpr DSMath::Vector4 REVERSE_LAMP_COLOR {1.0f, 1.0f, 1.0f, 1.0f};

            constexpr float MODEL_SCALE = 0.0005f;  // モデルのスケール

            constexpr float RIGHT_AXLE  = 1.8f;    // 車体のローカルX座標で右側の車軸位置
            constexpr float LEFT_AXLE   = -1.72f;  // 車体のローカルX座標で左側の車軸位置
            constexpr float FRONT_AXLE  = 2.9f;    // 前輪のローカルZ座標
            constexpr float REAR_AXLE   = -2.4f;   // 後輪のローカルZ座標
            constexpr float HEIGHT_AXLE = 1.3f;    // 車体のローカルY座標で車軸の高さ

            constexpr float MAX_STEERING_DEGREES     = 35.0f;  // 内側前輪の最大舵角
            constexpr float STEERING_RESPONSE        = 11.0f;  // 臨界減衰の応答係数 [1/s]
            constexpr float STEERING_RETURN_RESPONSE = 13.5f;

            // 開発側の横速度補正 [0, 1]。0=補正なし、1=全除去。
            // 接地輪の値を荷重で平均して車体に1回適用する。中間値は60Hzでの除去割合。
            constexpr float FRONT_LATERAL_CORRECTION = 0.3f;
            constexpr float REAR_LATERAL_CORRECTION  = 0.3f;

            // 発進補助。徐々に立ち上げ、速度の上昇に合わせて弱める。
            constexpr float LAUNCH_START_SPEED  = 10.0f;   // 補助を開始できる速度 (m/s)
            constexpr float LAUNCH_END_SPEED    = 20.0f;   // 補助が終了する速度 (m/s)
            constexpr float LAUNCH_ACCELERATION = 400.0f;  // タイヤに要求する最大の補助加速度 [m/s^2]
            constexpr float LAUNCH_RAMP_TIME    = 2.8f;    // 補助の立ち上がり時間 (秒)

            // 車輪の位置と名前を定義
            constexpr std::array<DSMath::Vector3, Car::WHEEL_COUNT> WHEEL_POSITIONS = {
                DSMath::Vector3 {RIGHT_AXLE, HEIGHT_AXLE, FRONT_AXLE},
                DSMath::Vector3 {RIGHT_AXLE, HEIGHT_AXLE, REAR_AXLE},
                DSMath::Vector3 {LEFT_AXLE, HEIGHT_AXLE, FRONT_AXLE},
                DSMath::Vector3 {LEFT_AXLE, HEIGHT_AXLE, REAR_AXLE},
            };
            constexpr std::array<std::string_view, Car::WHEEL_COUNT> WHEEL_NAMES = {"Front Right", "Rear Right", "Front Left", "Rear Left"};

            /// <summary>
            /// 後軸の延長線上に共通の旋回中心を持つよう、内側前輪の舵角から各輪の舵角を求める。
            /// </summary>
            /// <param name="innerAngle">内側前輪の操舵角 [rad]</param>
            /// <returns>各輪の操舵角 [rad]</returns>
            std::array<float, Car::WHEEL_COUNT> CalculateSteeringAngles(float innerAngle)
            {
                const float curvature   = std::tan(innerAngle) / (FRONT_AXLE - REAR_AXLE);
                const float innerWheelX = innerAngle >= 0.0f ? RIGHT_AXLE : LEFT_AXLE;
                std::array<float, Car::WHEEL_COUNT> angles {};
                for (std::size_t i = 0; i < angles.size(); ++i)
                {
                    const auto& mount = WHEEL_POSITIONS[i];
                    angles[i]         = std::atan2((mount.z - REAR_AXLE) * curvature, 1.0f - (mount.x - innerWheelX) * curvature);
                }
                return angles;
            }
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
            m_startRotation(DSMath::Quaternion::CreateFromAxisAngle(DSMath::Vector3::UnitY, DirectX::XMConvertToRadians(startYaw))),
            m_pRigidbody(nullptr),
            m_suspensions {},
            m_wheels {},
            m_pWheelVisual(nullptr),
            m_controlInput {},
            m_driveState {},
            m_driveForce(0.0f),
            m_wheelSteeringAngle(0.0f),
            m_steeringAngularSpeed(0.0f),
            m_visualSteeringAngle(0.0f),
            m_launchAssistActive(false),
            m_launchAssistElapsed(0.0f)
        {}

        /// <summary>
        /// コンポーネントの追加と初期化
        /// </summary>
        void Car::OnAwake()
        {
            ModelObject::OnAwake();

            m_pTransform->SetPosition(m_startPosition);
            m_pTransform->SetRotation(m_startRotation);
            m_pTransform->SetScale(MODEL_SCALE, MODEL_SCALE, MODEL_SCALE);

            if (auto renderer = GetModelRenderer())
            {
                renderer->SetReceiveShadow(false);
            }

            // Rigidbody (物理) 追加
            m_pRigidbody = AddComponent<Component::Rigidbody>();
            m_pRigidbody->SetMass(250.0f);
            m_pRigidbody->SetDrag(0.1f);  // 空気抵抗+転がり抵抗（調整が必要）
            m_pRigidbody->SetUseGravity(true);
            m_pRigidbody->SetSolverIterations(32, 8);
            m_pRigidbody->SetUseSpeculativeCCD(true);

            // Collider (当たり判定形状) 追加
            my::observer_ptr<Component::BoxCollider> mainCollider = AddComponent<Component::BoxCollider>();
            mainCollider->SetSize({4.0f, 2.1f, 8.5f});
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
                settings.mountPosition = WHEEL_POSITIONS[i];

                // 車輪コンポーネントを追加と初期化
                m_wheels[i] = AddComponent<Component::Wheel>(WHEEL_NAMES[i], isFront, settings);
                m_wheels[i]->SetLateralCorrection(isFront ? FRONT_LATERAL_CORRECTION : REAR_LATERAL_CORRECTION);

                // サスペンションコンポーネントを保存
                m_suspensions[i] = m_wheels[i]->GetSuspension();
            }

            m_pWheelVisual = AddComponent<Component::WheelVisual>(m_wheels, MODEL_SCALE, WHEEL_NODE_NAMES, ARM_NODE_NAMES);

            // 後退時にレンズの赤みが残らないように、点灯中は発光色でランプの色を決める。
            Graphics::Assets::Material::Data data {};
            data.ambient   = DSMath::Color(0.0f, 0.0f, 0.0f, 1.0f);
            data.diffuse   = DSMath::Color(0.0f, 0.0f, 0.0f, 1.0f);
            data.specular  = DSMath::Color(0.2f, 0.2f, 0.2f, 1.0f);
            data.shininess = 32.0f;

            m_tailLampMaterial = std::make_shared<Graphics::Assets::Material>();
            if (!m_tailLampMaterial->Create(data))
            {
                m_tailLampMaterial.reset();
            }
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

            m_tailLampNodeIndices.clear();
            if (auto renderer = GetModelRenderer())
            {
                for (const auto name : TAIL_LAMP_NODE_NAMES)
                {
                    if (const auto nodeIndex = renderer->FindNodeIndex(name))
                    {
                        m_tailLampNodeIndices.emplace_back(*nodeIndex);
                    }
                }
                UpdateTailLamps();
            }
        }

        /// <summary>
        /// 車体に所有させたコンポーネントを終了する。
        /// </summary>
        void Car::OnDestroy()
        {
            Deactivation();
            m_tailLampMaterial.reset();
            m_tailLampNodeIndices.clear();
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
            if (m_drivingSoundsActive)
            {
                MuteDrivingSounds();
            }
            ResetControls();
        }

        /// <summary>
        /// 更新
        /// </summary>
        void Car::Update()
        {
            ReadControlInput();

            GameObject::Update();
        }

        /// <summary>
        /// 車輪に駆動力を加える
        /// </summary>
        void Car::FixedUpdate()
        {
            if (!m_pTransform || !m_pRigidbody || !m_pRigidbody->IsActiveInHierarchy() || !AreWheelsReady())
            {
                return;
            }

            const float dt = Utility::Timer::FIXED_DELTA_TIME;

            // Update後にUIが入力を遮断した場合も、この物理ステップから無入力にする。
            const ControlInput input = !m_controlsEnabled || API::Input().IsGameplayInputBlocked() ? ControlInput {} : m_controlInput;

            const float forwardSpeed = m_pRigidbody->GetVelocity().Dot(m_pTransform->GetForward());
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
                // 状態が切り替わったら、以前の駆動力を持ち越さない。
                m_driveForce = 0.0f;

                // 前進・後退への切り替えで補助を開始する。制動後の発進・低速での切り返しも対象。
                // 入力解除・制動では補助を終了し、次の発進では立ち上がり時間をリセットする。
                // 横滑りや落下中を停止とみなさないよう、前後速度ではなく全体の速さで判定する。
                // 前進・後退の状態で、速度が補助開始速度以下なら補助を有効にする
                const bool isForwardOrReverse =
                    currentState == State::CarDriveState::State::Forward || currentState == State::CarDriveState::State::Reverse;

                // 速度が補助開始速度以下かどうかを判定する
                const bool isBelowLaunchSpeed = m_pRigidbody->GetVelocity().LengthSquared() <= LAUNCH_START_SPEED * LAUNCH_START_SPEED;

                m_launchAssistActive  = isForwardOrReverse && isBelowLaunchSpeed;
                m_launchAssistElapsed = 0.0f;
            }

            // 駆動力とステアリング角を更新する
            UpdateDriveForce(dt);
            UpdateWheelSteering(input.steering, dt);

            // 駆動・発進補助の上限速度 [m/s]。前進・バックを個別に調整する（正の値）。
            constexpr float FORWARD_MAX_SPEED = 300.0f;
            constexpr float REVERSE_MAX_SPEED = 10.0f;
            constexpr float BRAKE_FORCE       = 3000.0f;

            const float maxSpeed = m_driveState.GetState() == State::CarDriveState::State::Reverse ? REVERSE_MAX_SPEED : FORWARD_MAX_SPEED;
            const float brake    = !m_controlsEnabled || m_driveState.GetState() == State::CarDriveState::State::Braking ? BRAKE_FORCE : 0.0f;

            // タイヤの周速だけでなく車体の実速度でも制限する。上限手前の1 m/sで駆動力を弱める。
            const float speedLimit        = (std::max)(maxSpeed, 0.01f);
            const float driveDirection    = m_driveState.GetState() == State::CarDriveState::State::Reverse ? -1.0f : 1.0f;
            const float speedFade         = std::clamp((speedLimit - forwardSpeed * driveDirection) / (std::min)(speedLimit, 1.0f), 0.0f, 1.0f);
            const float limitedDriveForce = m_driveForce * speedFade;

            // 接地判定と摩擦力には、操舵入力から求めた舵角を使用する。
            const auto steeringAngles = CalculateSteeringAngles(m_wheelSteeringAngle);
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                m_wheels[i]->SetDriveForces(limitedDriveForce / WHEEL_COUNT, brake / WHEEL_COUNT, speedLimit);
                m_wheels[i]->SetSteeringAngle(steeringAngles[i]);
            }

            // 全SuspensionのFixedUpdateで、同じステップの接地・ばね・減衰を計算する。
            // Wheelはここでは力を加えないため、コンポーネントの追加順に依存しない。
            GameObject::FixedUpdate();

            // 車軸ごとに1回、Suspension内で左右の支持力を補正する。
            m_suspensions[2]->ApplyAntiRoll(*m_suspensions[0]);
            m_suspensions[3]->ApplyAntiRoll(*m_suspensions[1]);

            // 発進補助を含む駆動力は、各輪の回転と接地摩擦を通じて車体に伝える。
            const float assistAcceleration = CalculateLaunchAssistAcceleration(dt, speedLimit);
            Component::Wheel::SimulateVehicle(*this, dt, assistAcceleration);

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

            const bool grounded = CountGroundedWheels() > 0;
            UpdateVisualSteering(forwardSpeed, grounded, dt);

            // 全ての車輪が接地していない場合、重力を強めることで落下速度を増す。
            if (!grounded)
            {
                constexpr float AIR_GRAVITY_SCALE = 1.4f;
                m_pRigidbody->AddForce(DSMath::Vector3(0.0f, -9.81f * (AIR_GRAVITY_SCALE - 1.0f), 0.0f), Component::ForceMode::ACCELERATION);
            }
        }

        /// <summary>
        /// 待機中からループを開始し、走行中は音量と音程だけを変える。
        /// </summary>
        void Car::StartDrivingSounds()
        {
            ResetDrivingSounds();
            for (const auto* key : DRIVING_LOOPS)
            {
                API::Audio().Play(key);
            }
            m_drivingSoundsActive = true;
        }

        /// <summary>
        /// ゴールやシーン遷移のフェードを車速による音量更新で上書きしない。
        /// </summary>
        /// <param name="seconds">フェード時間 [秒]</param>
        void Car::FadeOutDrivingSounds(float seconds)
        {
            m_drivingSoundsActive = false;
            for (const auto* key : DRIVING_LOOPS)
            {
                API::Audio().FadeOut(key, seconds);
            }
        }

        /// <summary>
        /// ポーズ中もループの再生位置を保ち、発進と着地の余韻は止める。
        /// </summary>
        void Car::MuteDrivingSounds()
        {
            for (const auto* key : DRIVING_LOOPS)
            {
                API::Audio().SetVolume(key, 0.0f);
            }
            API::Audio().Stop("SandLaunchSE");
            API::Audio().Stop("LandingSE");
        }

        /// <summary>
        /// 再配置時に前の車速や空転を持ち越さず、アイドリングに戻す。
        /// </summary>
        void Car::ResetDrivingSounds()
        {
            m_engineSpeedRatio    = 0.0f;
            m_launchSoundCooldown = 0.0f;
            MuteDrivingSounds();
            API::Audio().SetFrequencyRatio("EngineIdleSE", 1.0f);
            API::Audio().SetFrequencyRatio("EngineDriveSE", 0.62f);
            API::Audio().SetVolume("EngineIdleSE", IDLE_VOLUME);
        }

        /// <summary>
        /// 車速、駆動、接地状態と砂煙に走行音を合わせる。
        /// </summary>
        /// <param name="deltaTime">固定更新間隔（秒）</param>
        /// <param name="useLaunchDust">砂煙の発生に発進音を合わせるか。タイトルでは空転終了に合わせる。</param>
        void Car::UpdateDrivingSounds(float deltaTime, bool useLaunchDust)
        {
            if (!m_drivingSoundsActive)
            {
                return;
            }

            using DriveState       = State::CarDriveState::State;
            const auto state       = GetDriveState();
            const bool driving     = state == DriveState::Forward || state == DriveState::Reverse;
            const bool spinning    = IsWheelSpinning();
            const bool grounded    = CountGroundedWheels() > 0;
            const float speed      = CalculatePlanarSpeedMps();
            const float speedRatio = std::clamp(speed / FULL_SOUND_SPEED, 0.0f, 1.0f);

            // 駆動中は低速から回転を上げ、空転やジャンプでは車速が伸びなくても吹け上がる。
            constexpr float ENGINE_RESPONSE = 0.16f;
            float target = driving ? 0.24f + 0.76f * speedRatio : 0.56f * speedRatio;
            if (spinning || (driving && !grounded))
            {
                target = (std::max)(target, spinning ? 0.55f : 0.94f);
            }
            m_engineSpeedRatio = std::lerp(m_engineSpeedRatio, target, deltaTime / (ENGINE_RESPONSE + deltaTime));

            auto& audio = API::Audio();
            audio.SetFrequencyRatio("EngineIdleSE", std::lerp(1.0f, 1.92f, m_engineSpeedRatio));
            audio.SetFrequencyRatio("EngineDriveSE", std::lerp(0.62f, 1.25f, m_engineSpeedRatio));
            audio.SetVolume("EngineIdleSE", IDLE_VOLUME * (1.0f - m_engineSpeedRatio));
            audio.SetVolume("EngineDriveSE", DRIVE_VOLUME * m_engineSpeedRatio);

            // タイヤの音だけを離地中に消し、風切りはジャンプ中も車速に追従させる。
            const float ratio = std::clamp((speed - WIND_START_SPEED) / (FULL_SOUND_SPEED - WIND_START_SPEED), 0.0f, 1.0f);
            audio.SetVolume("WindSpeedSE", WIND_MAX_VOLUME * ratio);
            audio.SetVolume("SandRollSE", grounded ? SAND_ROLL_VOLUME * std::sqrt(speedRatio) : 0.0f);

            // 砂煙の最初の固定更新だけを使い、4輪の着地を車体1台分として鳴らす。
            constexpr float LAUNCH_SOUND_INTERVAL = 1.38f;  // SandLaunch.wav の長さ [s]
            m_launchSoundCooldown = (std::max)(0.0f, m_launchSoundCooldown - deltaTime);
            const auto dust = FindComponent<Component::SandDustRenderer>();
            if (!dust || !dust->IsActiveInHierarchy())
            {
                return;
            }
            if (dust->IsLandingBurst())
            {
                audio.Play("LandingSE");
            }
            else if (useLaunchDust && dust->IsLaunchBurst() && m_launchSoundCooldown <= 0.0f)
            {
                audio.Play("SandLaunchSE");
                m_launchSoundCooldown = LAUNCH_SOUND_INTERVAL;
            }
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
                m_suspensions[i]->ApplyTuning(front ? profile.front : profile.rear,
                                              {front ? profile.antiRoll.frontStiffness : profile.antiRoll.rearStiffness, profile.antiRoll.maxForce});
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
        /// サスペンションのチューニング情報を収集する内部関数
        /// </summary>
        /// <returns>収集したサスペンションチューニングプロファイル</returns>
        Data::SuspensionTuningProfile Car::CollectTuning() const
        {
            Data::SuspensionTuningProfile profile;
            if (m_suspensions[0])
            {
                profile.front                   = m_suspensions[0]->GetTuning();
                profile.antiRoll.frontStiffness = m_suspensions[0]->GetAntiRollSettings().stiffness;
                profile.antiRoll.maxForce       = m_suspensions[0]->GetAntiRollSettings().maxForce;
            }
            if (m_suspensions[1])
            {
                profile.rear                   = m_suspensions[1]->GetTuning();
                profile.antiRoll.rearStiffness = m_suspensions[1]->GetAntiRollSettings().stiffness;
            }
            return profile;
        }

        /// <summary>
        /// 走行状態に応じて、車の駆動力を徐々に立ち上げる内部関数
        /// </summary>
        /// <param name="deltaTime">固定更新間隔</param>
        void Car::UpdateDriveForce(float deltaTime)
        {
            // 接地点で駆動するため、重心の高い車体が発進時に後転しない強さにする。
            constexpr float ENGINE_FORCE            = 1500.0f;
            constexpr float DRIVE_FORCE_CHANGE_RATE = 8000.0f;

            if (!std::isfinite(deltaTime) || deltaTime <= 0.0f)
            {
                m_driveForce = 0.0f;
                return;
            }

            float targetForce = 0.0f;
            switch (m_driveState.GetState())
            {
                case State::CarDriveState::State::Forward:
                    targetForce = ENGINE_FORCE;
                    break;
                case State::CarDriveState::State::Reverse:
                    targetForce = -ENGINE_FORCE;
                    break;
                case State::CarDriveState::State::Coasting:
                case State::CarDriveState::State::Braking:
                    m_driveForce = 0.0f;
                    return;
            }

            const float maxChange = DRIVE_FORCE_CHANGE_RATE * deltaTime;
            m_driveForce += std::clamp(targetForce - m_driveForce, -maxChange, maxChange);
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

            const float targetAngle = std::clamp(steeringInput, -1.0f, 1.0f) * DirectX::XMConvertToRadians(MAX_STEERING_DEGREES);

            // 臨界減衰の解析解で角度と角速度を更新し、切り返しでも角速度を連続させる。
            const float response   = targetAngle == 0.0f ? STEERING_RETURN_RESPONSE : STEERING_RESPONSE;
            const float offset     = m_wheelSteeringAngle - targetAngle;
            const float slope      = m_steeringAngularSpeed + response * offset;
            const float decay      = std::exp(-response * deltaTime);
            m_wheelSteeringAngle   = targetAngle + (offset + slope * deltaTime) * decay;
            m_steeringAngularSpeed = (m_steeringAngularSpeed - response * slope * deltaTime) * decay;
        }

        /// <summary>
        /// 車体の前後速度と旋回角速度から、描画用の前輪の舵角を求める。
        /// </summary>
        /// <param name="forwardSpeed">車体の前後速度（前進が正）[m/s]</param>
        /// <param name="grounded">いずれかの車輪が接地しているか</param>
        /// <param name="deltaTime">固定更新間隔（秒）</param>
        void Car::UpdateVisualSteering(float forwardSpeed, bool grounded, float deltaTime)
        {
            constexpr float BLEND_START_SPEED = 0.5f;   // 実際の旋回を反映し始める速度 [m/s]
            constexpr float BLEND_END_SPEED   = 2.0f;   // 実際の旋回だけで舵角を決める速度 [m/s]
            constexpr float RESPONSE_TIME     = 0.05f;  // 旋回角速度の細かな変動を抑える応答時間 [秒]

            if (!m_pWheelVisual)
            {
                return;
            }

            // 停車中や空中では入力に従い、走り出したら実際の旋回に滑らかに切り替える。
            float targetAngle   = m_wheelSteeringAngle;
            const float speed   = std::abs(forwardSpeed);
            const float yawRate = m_pRigidbody->GetAngularVelocity().Dot(m_pTransform->GetUp());
            if (grounded && std::isfinite(speed) && std::isfinite(yawRate) && speed > BLEND_START_SPEED)
            {
                // 後退時は旋回方向を反転し、内輪の位置での前後速度から舵角を逆算する。
                const float turnRate    = forwardSpeed < 0.0f ? -yawRate : yawRate;
                const float innerWheelX = turnRate >= 0.0f ? RIGHT_AXLE : LEFT_AXLE;
                const float innerSpeed  = speed - innerWheelX * turnRate;
                const float angle       = std::atan2((FRONT_AXLE - REAR_AXLE) * turnRate, innerSpeed);
                const float maxAngle    = DirectX::XMConvertToRadians(MAX_STEERING_DEGREES);
                const float blend       = std::clamp((speed - BLEND_START_SPEED) / (BLEND_END_SPEED - BLEND_START_SPEED), 0.0f, 1.0f);
                targetAngle             = std::lerp(m_wheelSteeringAngle, std::clamp(angle, -maxAngle, maxAngle), blend);
            }

            m_visualSteeringAngle = std::lerp(m_visualSteeringAngle, targetAngle, deltaTime / (RESPONSE_TIME + deltaTime));
            m_pWheelVisual->SetSteeringAngles(CalculateSteeringAngles(m_visualSteeringAngle));
        }

        /// <summary>
        /// 発進補助の経過時間を更新し、駆動方向に応じた補助加速度を求める
        /// </summary>
        /// <param name="deltaTime">固定更新間隔（秒）</param>
        /// <param name="maxSpeed">現在の駆動方向の上限速度 [m/s]</param>
        /// <returns>前進を正とする補助加速度 [m/s^2]</returns>
        float Car::CalculateLaunchAssistAcceleration(float deltaTime, float maxSpeed)
        {
            // 補助の開始・入力解除による終了は、FixedUpdateの走行状態切り替えで管理する。
            if (!m_launchAssistActive)
            {
                return 0.0f;
            }

            if (CountGroundedWheels() == 0)
            {
                // 空中では発進補助の経過時間を進めない。
                return 0.0f;
            }

            // 横滑り・上下移動も含む車体の速さで、補助の終了を判定する。
            const float speed    = m_pRigidbody->GetVelocity().Length();
            const float endSpeed = (std::min)(LAUNCH_END_SPEED, maxSpeed);
            if (!std::isfinite(speed) || !std::isfinite(deltaTime) || deltaTime <= 0.0f || speed >= endSpeed)
            {
                // 一度終了したら、押し続けたまま減速しても補助を再開しない。
                m_launchAssistActive = false;
                return 0.0f;
            }

            // 経過時間を0～1へ変換し、Smoothstep（t*t*(3-2*t)）で補助を滑らかに立ち上げる。
            m_launchAssistElapsed    = (std::min)(m_launchAssistElapsed + deltaTime, LAUNCH_RAMP_TIME);
            const float rampProgress = m_launchAssistElapsed / LAUNCH_RAMP_TIME;
            const float rampScale    = rampProgress * rampProgress * (3.0f - 2.0f * rampProgress);

            // 速度側は逆向きのSmoothstep。終了速度に近づくほど補助が0へ近づく。
            const float speedProgress = std::clamp(speed / endSpeed, 0.0f, 1.0f);
            const float speedScale    = 1.0f - speedProgress * speedProgress * (3.0f - 2.0f * speedProgress);

            // 切り返し時も、新しく入力した駆動方向へ加速する。
            const bool isForward       = m_driveState.GetState() == State::CarDriveState::State::Forward;
            const float driveDirection = isForward ? 1.0f : -1.0f;
            // 補助単体で1ステップ中に終了速度を越えないよう、残りの速度差でも制限する。
            return driveDirection * (std::min)(LAUNCH_ACCELERATION * rampScale * speedScale, (endSpeed - speed) / deltaTime);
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
        /// ブレーキ入力による制動時は赤、後退時は白でテールランプを点灯し、それ以外は元のマテリアルに戻す。
        /// </summary>
        void Car::UpdateTailLamps()
        {
            auto renderer = GetModelRenderer();
            if (!renderer || !m_tailLampMaterial)
            {
                return;
            }

            using DriveState     = State::CarDriveState::State;
            const auto state     = GetDriveState();
            const bool brakeLamp = state == DriveState::Braking && m_controlInput.drive == State::CarDriveState::Input::Reverse;
            const bool lit       = brakeLamp || state == DriveState::Reverse;
            if (lit)
            {
                m_tailLampMaterial->SetEmission(brakeLamp ? BRAKE_LAMP_COLOR : REVERSE_LAMP_COLOR);
            }

            for (const auto nodeIndex : m_tailLampNodeIndices)
            {
                renderer->SetNodeMaterial(nodeIndex, lit ? m_tailLampMaterial : nullptr);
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

            m_driveForce           = 0.0f;
            m_wheelSteeringAngle   = 0.0f;
            m_steeringAngularSpeed = 0.0f;
            m_visualSteeringAngle  = 0.0f;
            m_launchAssistActive   = false;
            m_launchAssistElapsed  = 0.0f;
            m_launchSoundCooldown  = 0.0f;
            if (m_pWheelVisual)
            {
                m_pWheelVisual->SetSteeringAngles({});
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

        /// <summary>
        /// フリーランで車体と車輪の姿勢をリセットする
        /// </summary>
        void Car::ResetVehiclePose()
        {
            ResetControls();
            ResetDrivingSounds();
            if (auto dust = FindComponent<Component::SandDustRenderer>())
            {
                dust->ResetWheelHistory();
            }
            if (!m_pTransform || !m_pRigidbody || !AreWheelsReady())
            {
                return;
            }
            m_pRigidbody->SetPose(m_startPosition, m_startRotation);
            m_pRigidbody->SetVelocity(DSMath::Vector3::Zero);
            m_pRigidbody->SetAngularVelocity(DSMath::Vector3::Zero);
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                m_suspensions[i]->ResetState();
                m_wheels[i]->ResetState();
            }
        }
    }  // namespace Object
}  // namespace Game
