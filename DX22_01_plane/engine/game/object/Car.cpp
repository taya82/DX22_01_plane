//インクルード=================================================
#include "Car.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "engine/ShaderType.h"
#include "engine/game/component/BoxCollider.h"
#include "engine/game/component/MeshRenderer.h"
#include "engine/game/component/Rigidbody.h"
#include "engine/game/component/Suspension.h"
#include "engine/game/component/Transform.h"
#include "engine/game/component/Wheel.h"
#include "engine/game/component/WheelCollider.h"
#include "engine/game/component/WheelVisual.h"

// API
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
            // コライダーと回転状態に同期するモデル内の車輪ノード（前右、後右、前左、後左）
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

            constexpr float RIGHT_AXLE  = 1.8f;    // 車体のローカルX座標で右側の車軸位置
            constexpr float LEFT_AXLE   = -1.72f;  // 車体のローカルX座標で左側の車軸位置
            constexpr float FRONT_AXLE  = 3.1f;    // 前輪のローカルZ座標
            constexpr float REAR_AXLE   = -2.2f;   // 後輪のローカルZ座標
            constexpr float HEIGHT_AXLE = 1.3f;    // 車体のローカルY座標で車軸の高さ

            // 操作感の調整値。力による補助なので、速度や姿勢を目標へ直接固定しない。
            constexpr float LOW_SPEED_STEERING_DEGREES  = 35.0f;
            constexpr float HIGH_SPEED_STEERING_DEGREES = 35.0f;
            constexpr float STEERING_FADE_START_SPEED   = 8.0f;
            constexpr float STEERING_FADE_END_SPEED     = 30.0f;
            constexpr float STEERING_SPEED_DEGREES      = 240.0f;
            constexpr float STEERING_RETURN_DEGREES     = 300.0f;

            // 発進補助。徐々に立ち上げ、速度の上昇に合わせて弱める。
            constexpr float LAUNCH_START_SPEED  = 10.0f;    // 補助を開始できる速度 (m/s)
            constexpr float LAUNCH_END_SPEED    = 20.0f;    // 補助が終了する速度 (m/s)
            constexpr float LAUNCH_ACCELERATION = 2400.0f;  // 車体へ加える最大の加速度 (m/s^2)
            constexpr float LAUNCH_RAMP_TIME    = 2.8f;     // 補助の立ち上がり時間 (秒)

            // 旋回補助。上下軸まわりの角加速度で、目標の旋回速度へ近づける。
            constexpr float TURN_ASSIST_START_SPEED         = 0.5f;    // 補助を開始する前後速度 (m/s)
            constexpr float TURN_ASSIST_FULL_SPEED          = 3.0f;    // 補助が十分に効く前後速度 (m/s)
            constexpr float TURN_ASSIST_LOW_SPEED_YAW_RATE  = 100.0f;  // 低速時の目標旋回速度の上限 (度/秒)
            constexpr float TURN_ASSIST_HIGH_SPEED_YAW_RATE = 45.0f;   // 高速時の目標旋回速度の上限 (度/秒)
            constexpr float TURN_ASSIST_RESPONSE            = 6.0f;    // 目標旋回速度への追従の強さ (1/秒)
            constexpr float TURN_ASSIST_MAX_ACCELERATION    = 360.0f;  // 補助の角加速度の上限 (度/秒^2)

            // 車輪の位置と名前を定義
            constexpr std::array<DSMath::Vector3, Car::WHEEL_COUNT> WHEEL_POSITIONS = {
                DSMath::Vector3 {RIGHT_AXLE, HEIGHT_AXLE, FRONT_AXLE},
                DSMath::Vector3 {RIGHT_AXLE, HEIGHT_AXLE, REAR_AXLE},
                DSMath::Vector3 {LEFT_AXLE, HEIGHT_AXLE, FRONT_AXLE},
                DSMath::Vector3 {LEFT_AXLE, HEIGHT_AXLE, REAR_AXLE},
            };
            constexpr std::array<std::string_view, Car::WHEEL_COUNT> WHEEL_NAMES = {"Front Right",
                                                                                    "Rear Right",
                                                                                    "Front Left",
                                                                                    "Rear Left"};
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="layer">レイヤー</param>
        /// <param name="scene">所属しているシーン</param>
        Car::Car(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            GameObject(layer, scene)
        {}

        /// <summary>
        /// デフォルトデストラクタ
        /// </summary>
        Car::~Car() = default;

        /// <summary>
        /// コンポーネントの追加と初期化
        /// </summary>
        void Car::OnAwake()
        {
            GameObject::OnAwake();

            const auto meshRenderer = AddComponent<Component::MeshRenderer>();

            m_pTransform->SetPosition(0.0f, 15.0f, 0.0f);
            m_pTransform->SetScale(MODEL_SCALE, MODEL_SCALE, MODEL_SCALE);

            //3Dモデルデータ
            std::u8string modelFile = u8"assets/model/car/tinker.fbx";
            std::string tmpStr1(reinterpret_cast<const char*>(modelFile.c_str()), modelFile.size());
            //テクスチャディレクトリ
            std::string texDirectory = "assets/model/car";

            std::shared_ptr<const Graphics::Assets::MeshAsset> mesh =
                API::Mesh().LoadStaticMesh(tmpStr1, texDirectory, true);

            // メッシュとマテリアルをセット
            meshRenderer->SetShader(
                API::Shader().Load(Graphics::Assets::ShaderType::Vertex, "assets/shader/vs/VS_Standard.hlsl"));
            meshRenderer->SetShader(
                API::Shader().Load(Graphics::Assets::ShaderType::Pixel, "assets/shader/ps/PS_PhongShading.hlsl"));
            meshRenderer->SetMesh(std::move(mesh));
            meshRenderer->SetReceiveShadow(false);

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

                // サスペンションコンポーネントを保存
                m_suspensions[i] = m_wheels[i]->GetSuspension();
            }

            AddComponent<Component::WheelVisual>(m_wheels, MODEL_SCALE, WHEEL_NODE_NAMES, ARM_NODE_NAMES);
        }

        /// <summary>
        /// 車体に所有させたコンポーネントを終了する。
        /// </summary>
        void Car::OnDestroy()
        {
            Deactivation();
            m_wheels.fill(nullptr);
            m_suspensions.fill(nullptr);
            m_pRigidbody.reset();
            GameObject::OnDestroy();
        }

        /// <summary>
        /// 無効化時に入力と駆動状態をリセットする。
        /// </summary>
        void Car::OnDisable()
        {
            ResetControls();
        }

        /// <summary>
        /// 更新
        /// </summary>
        void Car::Update()
        {
            ReadControlInput();

            if (API::Input().IsKeyTrigger(VK_O))
            {
                ResetVehiclePose();
            }

            GameObject::Update();
        }

        /// <summary>
        /// 車輪に駆動力を加える
        /// </summary>
        void Car::FixedUpdate()
        {
            if (!m_pTransform || !m_pRigidbody || !AreWheelsReady())
            {
                return;
            }

            const float dt = Utility::Timer::FIXED_DELTA_TIME;

            // Update後にUIが入力を遮断した場合も、この物理ステップから無入力にする。
            const ControlInput input = API::Input().IsGameplayInputBlocked() ? ControlInput {} : m_controlInput;

            const float forwardSpeed = m_pRigidbody->GetVelocity().Dot(m_pTransform->GetForward());
            const auto previousState = m_driveState.GetState();
            m_driveState.Update(input.drive, forwardSpeed);

            if (m_driveState.GetState() != previousState)
            {
                // 状態が切り替わったら、以前の駆動力を持ち越さない。
                m_driveForce = 0.0f;

                // 前進・後退への切り替えで補助を開始する。制動後の発進・低速での切り返しも対象。
                // 入力解除・制動では補助を終了し、次の発進では立ち上がり時間をリセットする。
                // 横滑りや落下中を停止とみなさないよう、前後速度ではなく全体の速さで判定する。
                const auto currentState = m_driveState.GetState();

                // 前進・後退の状態で、速度が補助開始速度以下なら補助を有効にする
                const bool isForwardOrReverse = currentState == State::CarDriveState::State::Forward
                                                || currentState == State::CarDriveState::State::Reverse;

                // 速度が補助開始速度以下かどうかを判定する
                const bool isBelowLaunchSpeed =
                    m_pRigidbody->GetVelocity().LengthSquared() <= LAUNCH_START_SPEED * LAUNCH_START_SPEED;

                m_launchAssistActive  = isForwardOrReverse && isBelowLaunchSpeed;
                m_launchAssistElapsed = 0.0f;
            }

            // 駆動力とステアリング角を更新する
            UpdateDriveForce(dt);
            UpdateWheelSteering(input.steering, dt);

            // 駆動・発進補助の上限速度 [m/s]。前進・バックを個別に調整する（正の値）。
            constexpr float FORWARD_MAX_SPEED = 25.0f;
            constexpr float REVERSE_MAX_SPEED = 10.0f;
            constexpr float BRAKE_FORCE       = 3000.0f;

            const float maxSpeed =
                m_driveState.GetState() == State::CarDriveState::State::Reverse ? REVERSE_MAX_SPEED : FORWARD_MAX_SPEED;
            const float brake = m_driveState.GetState() == State::CarDriveState::State::Braking ? BRAKE_FORCE : 0.0f;

            // タイヤの周速だけでなく車体の実速度でも制限する。上限手前の1 m/sで駆動力を弱める。
            const float speedLimit     = (std::max)(maxSpeed, 0.01f);
            const float driveDirection = m_driveState.GetState() == State::CarDriveState::State::Reverse ? -1.0f : 1.0f;
            const float speedFade =
                std::clamp((speedLimit - forwardSpeed * driveDirection) / (std::min)(speedLimit, 1.0f), 0.0f, 1.0f);
            const float limitedDriveForce = m_driveForce * speedFade;

            // 各Wheelに駆動力と制動力を分配する。前輪のステアリング角は左右のWheelで同じ値を設定する。
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                m_wheels[i]->SetDriveForces(limitedDriveForce / WHEEL_COUNT, brake / WHEEL_COUNT, speedLimit);
                m_wheels[i]->SetSteeringAngle((i == 0 || i == 2) ? m_wheelSteeringAngle : 0.0f);
            }

            // 第1段階: 全SuspensionのFixedUpdateで、同じステップの接地・ばね・減衰を計算する。
            // Wheelはここでは力を加えないため、コンポーネントの追加順に依存しない。
            GameObject::FixedUpdate();

            // 第2段階: 車軸ごとに1回、Suspension内で左右の支持力を補正する。
            m_suspensions[2]->ApplyAntiRoll(*m_suspensions[0]);
            m_suspensions[3]->ApplyAntiRoll(*m_suspensions[1]);

            // 第3段階: 確定した支持力を使い、各Wheelが力と回転を更新する。
            for (std::size_t i = 0; i < WHEEL_COUNT; ++i)
            {
                m_wheels[i]->Simulate(dt);
#ifdef _DEBUG
                m_suspensions[i]->RecordTelemetry();
#endif
            }

            ApplyLaunchAssist(dt, speedLimit);
            ApplyTurnAssist(dt);
            ApplyLateralGrip();

            // 全ての車輪が接地していない場合、重力を強めることで落下速度を増す。
            if (CountGroundedWheels() == 0)
            {
                constexpr float AIR_GRAVITY_SCALE = 1.4f;
                m_pRigidbody->AddForce(DSMath::Vector3(0.0f, -9.81f * (AIR_GRAVITY_SCALE - 1.0f), 0.0f),
                                       Component::ForceMode::ACCELERATION);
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
                                              {front ? profile.antiRoll.frontStiffness : profile.antiRoll.rearStiffness,
                                               profile.antiRoll.maxForce});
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
        /// 車速と操舵入力から目標角度を求め、前輪のステアリング角を徐々に更新する内部関数
        /// </summary>
        /// <param name="steeringInput">左=-1、中央=0、右=1の操舵入力</param>
        /// <param name="deltaTime">固定更新間隔（秒）</param>
        void Car::UpdateWheelSteering(float steeringInput, float deltaTime)
        {
            // 必要なコンポーネントや有効な更新間隔がない場合は、現在の操舵角を維持する。
            if (!m_pTransform || !m_pRigidbody || !std::isfinite(deltaTime) || deltaTime <= 0.0f)
            {
                return;
            }

            // 車体の上下方向の速度を除き、車体の平面内での速さを操舵角の調整に使う。
            const auto bodyUp   = m_pTransform->GetUp();
            const auto velocity = m_pRigidbody->GetVelocity();

            const auto planarVelocity = velocity - bodyUp * velocity.Dot(bodyUp);
            const float planarSpeed   = planarVelocity.Length();

            if (!std::isfinite(planarSpeed))
            {
                return;
            }

            // 指定した速度区間で最大操舵角を線形補間し、高速時の切れ角を小さくする。
            // 区間外では、低速用または高速用の最大操舵角に固定する。
            const float speedRatio = std::clamp(
                (planarSpeed - STEERING_FADE_START_SPEED) / (STEERING_FADE_END_SPEED - STEERING_FADE_START_SPEED),
                0.0f,
                1.0f);
            const float maxAngleDegrees =
                LOW_SPEED_STEERING_DEGREES + (HIGH_SPEED_STEERING_DEGREES - LOW_SPEED_STEERING_DEGREES) * speedRatio;
            const float maxAngle    = DirectX::XMConvertToRadians(maxAngleDegrees);
            const float targetAngle = steeringInput * maxAngle;

            // 中央へ戻すときと切り込むときで角速度を切り替え、度/秒からラジアン/秒へ変換する。
            const bool isReturningToCenter   = targetAngle == 0.0f;
            const float steeringSpeedDegrees = isReturningToCenter ? STEERING_RETURN_DEGREES : STEERING_SPEED_DEGREES;
            const float steeringSpeed        = DirectX::XMConvertToRadians(steeringSpeedDegrees);
            const float maxAngleChange       = steeringSpeed * deltaTime;

            // 1回の更新で動かせる角度に制限し、目標角度を行き過ぎずに近づける。
            const float angleDifference = targetAngle - m_wheelSteeringAngle;
            m_wheelSteeringAngle += std::clamp(angleDifference, -maxAngleChange, maxAngleChange);
        }

        /// <summary>
        /// 発進中だけ車体に補助的な力を加える内部関数
        /// </summary>
        /// <param name="deltaTime">固定更新間隔（秒）</param>
        /// <param name="maxSpeed">現在の駆動方向の上限速度 [m/s]</param>
        void Car::ApplyLaunchAssist(float deltaTime, float maxSpeed)
        {
            // 補助の開始・入力解除による終了は、FixedUpdateの走行状態切り替えで管理する。
            if (!m_launchAssistActive)
            {
                return;
            }

            if (CountGroundedWheels() != 4)
            {
                // 空中ではステアリングによる姿勢変更や回転の抑制を行わない。
                return;
            }

            // 横滑り・上下移動も含む車体の速さで、補助の終了を判定する。
            const float speed    = m_pRigidbody->GetVelocity().Length();
            const float endSpeed = (std::min)(LAUNCH_END_SPEED, maxSpeed);
            if (!std::isfinite(speed) || !std::isfinite(deltaTime) || deltaTime <= 0.0f || speed >= endSpeed)
            {
                // 一度終了したら、押し続けたまま減速しても補助を再開しない。
                m_launchAssistActive = false;
                return;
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
            const float acceleration =
                driveDirection
                * (std::min)(LAUNCH_ACCELERATION * rampScale * speedScale, (endSpeed - speed) / deltaTime);
            const auto forward = m_pTransform->GetForward();

            // ACCELERATIONには加速度（m/s^2）を渡す。時間積分は物理側が行うのでdeltaTimeは掛けない。
            m_pRigidbody->AddForce(forward * acceleration, Component::ForceMode::ACCELERATION);
        }

        /// <summary>
        /// 接地中、ステアリング角に応じた旋回速度へ車体の回転を補助する内部関数
        /// </summary>
        /// <param name="deltaTime">固定更新間隔（秒）</param>
        void Car::ApplyTurnAssist(float deltaTime)
        {
            // 物理計算できない時間間隔、または力で動かない車体には補助を加えない。
            if (!std::isfinite(deltaTime) || deltaTime <= 0.0f || m_pRigidbody->IsKinematic())
            {
                return;
            }

            if (CountGroundedWheels() != 4)
            {
                // 空中ではステアリングによる姿勢変更や回転の抑制を行わない。
                return;
            }

            // 車体の上方向に対して十分に上を向く接触法線だけを、車輪を支える接触とみなす。
            // 全Suspensionの固定更新後に、現在の接地状態を使って補助する。
            constexpr float MIN_SUPPORT_NORMAL_DOT = 0.5f;
            const auto bodyUp                      = m_pTransform->GetUp();

            // 前後速度は進行方向の判定に、車体の上下成分を除いた速さは高速時の制限に使う。
            // ヨー角速度は車体の上下軸まわりだけを取り出し、ロール・ピッチとは分けて扱う。
            const auto velocity        = m_pRigidbody->GetVelocity();
            const auto planarVelocity  = velocity - bodyUp * velocity.Dot(bodyUp);
            const float forwardSpeed   = velocity.Dot(m_pTransform->GetForward());
            const float planarSpeed    = planarVelocity.Length();
            const float currentYawRate = m_pRigidbody->GetAngularVelocity().Dot(bodyUp);

            if (!std::isfinite(forwardSpeed) || !std::isfinite(planarSpeed) || !std::isfinite(currentYawRate)
                || !std::isfinite(m_wheelSteeringAngle))
            {
                return;
            }

            // 停止付近では目標速度と補助量の両方を弱め、その場旋回や前後切り替えの急変を防ぐ。
            const float lowSpeedRatio = std::clamp(
                (std::abs(forwardSpeed) - TURN_ASSIST_START_SPEED) / (TURN_ASSIST_FULL_SPEED - TURN_ASSIST_START_SPEED),
                0.0f,
                1.0f);
            const float lowSpeedScale = lowSpeedRatio * lowSpeedRatio * (3.0f - 2.0f * lowSpeedRatio);
            if (lowSpeedScale == 0.0f)
            {
                return;
            }

            // ステアリングと同じ速度帯で、目標旋回速度の上限を低速用から高速用へ補間する。
            const float highSpeedRatio = std::clamp(
                (planarSpeed - STEERING_FADE_START_SPEED) / (STEERING_FADE_END_SPEED - STEERING_FADE_START_SPEED),
                0.0f,
                1.0f);
            const float maxYawRate = DirectX::XMConvertToRadians(
                TURN_ASSIST_LOW_SPEED_YAW_RATE
                + (TURN_ASSIST_HIGH_SPEED_YAW_RATE - TURN_ASSIST_LOW_SPEED_YAW_RATE) * highSpeedRatio);

            // 既に滑らかに変化している操舵角を使用する。低速時の最大舵角を基準に-1～1へ正規化。
            const float steeringRatio =
                std::clamp(m_wheelSteeringAngle / DirectX::XMConvertToRadians(LOW_SPEED_STEERING_DEGREES), -1.0f, 1.0f);

            // 駆動入力ではなく実際の移動方向で反転するため、惰性走行・制動中も方向が一致する。
            const float travelDirection = std::copysign(1.0f, forwardSpeed);
            const float targetYawRate   = steeringRatio * maxYawRate * lowSpeedScale * travelDirection;

            // 目標との差に比例して加減速する。舵角が0へ戻ると、残っているヨー回転を抑える。
            // 補助単体で1ステップの間に目標を通り越さないよう、追従係数にも上限を設ける。
            constexpr float MAX_ACCELERATION = DirectX::XMConvertToRadians(TURN_ASSIST_MAX_ACCELERATION);

            const float yawRateError = targetYawRate - currentYawRate;
            const float response     = (std::min)(TURN_ASSIST_RESPONSE, 1.0f / deltaTime);

            const float angularAcceleration = std::clamp(yawRateError * response, -MAX_ACCELERATION, MAX_ACCELERATION);

            // 停止付近と一部の車輪しか接地していない状態では、補助の角加速度を弱める。
            //const float groundScale = static_cast<float>(groundedWheelCount) / static_cast<float>(m_wheels.size());
            const float assistedAngularAcceleration = angularAcceleration * lowSpeedScale /* * groundScale*/;

            // ACCELERATIONには角加速度（rad/s^2）を渡す。車体の上下軸まわりにだけ作用させる。
            m_pRigidbody->AddTorque(bodyUp * assistedAngularAcceleration, Component::ForceMode::ACCELERATION);
        }

        /// <summary>
        /// 車体の横滑りを力で抑える内部関数
        /// </summary>
        void Car::ApplyLateralGrip()
        {
            if (CountGroundedWheels() == 0)
            {
                return;
            }

            DSMath::Vector3 velocity = m_pRigidbody->GetVelocity();
            DSMath::Vector3 right    = m_pTransform->GetRight();

            // 内積を使って「横方向の速度成分」だけを取り出す
            float driftSpeed = velocity.Dot(right);

            // 横滑りを打ち消す力を加える
            // 横に滑っている速度の逆方向に力を加えることでグリップさせる
            constexpr float GRIP_FACTOR = 5000.0f;  // グリップ力の調整用定数

            DSMath::Vector3 frictionForce = -right * driftSpeed * GRIP_FACTOR;
            m_pRigidbody->AddForce(frictionForce);
        }

        /// <summary>
        /// 操作入力を収集する内部関数
        /// </summary>
        void Car::ReadControlInput()
        {
            m_controlInput = {};
            if (API::Input().IsGameplayInputBlocked())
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
                    m_controlInput.steering =
                        std::copysign((magnitude - STICK_DEAD_ZONE) / (1.0f - STICK_DEAD_ZONE), stickX);
                }
            }
        }

        /// <summary>
        /// 入力と各Wheelの駆動・操舵指示をリセットする。
        /// </summary>
        void Car::ResetControls()
        {
            m_controlInput = {};
            m_driveState.Reset();
            m_driveForce          = 0.0f;
            m_wheelSteeringAngle  = 0.0f;
            m_launchAssistActive  = false;
            m_launchAssistElapsed = 0.0f;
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
        /// 車体と車輪を初期位置へ戻す内部関数
        /// </summary>
        void Car::ResetVehiclePose()
        {
            ResetControls();
            if (!m_pTransform || !m_pRigidbody || !AreWheelsReady())
            {
                return;
            }
            m_pRigidbody->SetPose({0.0f, 15.0f, 0.0f}, m_pTransform->GetRotationQuaternion());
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
