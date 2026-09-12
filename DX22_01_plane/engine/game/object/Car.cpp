#include "Car.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <string_view>

#include "Wheel.h"
#include "engine/ShaderType.h"
#include "engine/game/component/BoxCollider.h"
#include "engine/game/component/MeshRenderer.h"
#include "engine/game/component/Rigidbody.h"
#include "engine/game/component/Suspension.h"
#include "engine/game/component/Transform.h"
#include "engine/game/component/WheelCollider.h"
#include "engine/game/scene/GameScene.h"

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
            ResetControls();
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
            ReadControlInput();

            if (API::Input().IsKeyTrigger(VK_O))
            {
                ResetVehiclePose();
            }

            GameObject::Update();
        }

        /// <summary>
        /// 操作入力を収集する。走行状態の決定は固定更新で行う。
        /// </summary>
        void Car::ReadControlInput()
        {
            m_controlInput = {};
            if (API::Input().IsGameplayInputBlocked())
            {
                return;
            }

            // 同時押し時の優先順位は従来どおりWとDを優先する。
            if (API::Input().IsKeyPress(VK_W))
            {
                m_controlInput.drive = State::CarDriveState::Input::Forward;
            }
            else if (API::Input().IsKeyPress(VK_S))
            {
                m_controlInput.drive = State::CarDriveState::Input::Reverse;
            }

            if (API::Input().IsKeyPress(VK_D))
            {
                m_controlInput.steering = 1.0f;
            }
            else if (API::Input().IsKeyPress(VK_A))
            {
                m_controlInput.steering = -1.0f;
            }
        }

        /// <summary>
        /// リセット・無効化で古い入力と駆動状態を残さない。
        /// </summary>
        void Car::ResetControls()
        {
            m_controlInput = {};
            m_driveState.Reset();
            m_driveForce          = 0.0f;
            m_launchAssistActive  = false;
            m_launchAssistElapsed = 0.0f;
            m_wheelSteeringAngle  = 0.0f;
            if (m_pSuspension)
            {
                m_pSuspension->SetSteeringAngle(m_wheelSteeringAngle);
            }
        }

        /// <summary>
        /// 車体と車輪を初期位置へ戻す。
        /// </summary>
        void Car::ResetVehiclePose()
        {
            ResetControls();
            if (!m_pTransform || !m_pRigidbody || !m_pSuspension)
            {
                return;
            }
            m_pRigidbody->SetPose({0.0f, 25.0f, 0.0f}, m_pTransform->GetRotationQuaternion());
            m_pRigidbody->SetVelocity(DSMath::Vector3::Zero);
            m_pRigidbody->SetAngularVelocity(DSMath::Vector3::Zero);
            m_pSuspension->ResetWheelPoses();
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
                m_launchAssistActive =
                    (currentState == State::CarDriveState::State::Forward
                     || currentState == State::CarDriveState::State::Reverse)
                    && m_pRigidbody->GetVelocity().LengthSquared() <= LAUNCH_START_SPEED * LAUNCH_START_SPEED;
                m_launchAssistElapsed = 0.0f;
            }

            UpdateDriveForce(dt);
            UpdateWheelSteering(input.steering, dt);
            ApplyWheelForces(dt);
            ApplyLaunchAssist(dt);
            ApplyTurnAssist(dt);
            ApplyLateralGrip();
            m_pSuspension->SetSteeringAngle(m_wheelSteeringAngle);

            GameObject::FixedUpdate();
        }

        /// <summary>
        /// 発進中だけ車体に連続的な力を加え、終了速度に向けて滑らかに弱める。
        /// </summary>
        /// <param name="deltaTime">固定更新間隔（秒）</param>
        void Car::ApplyLaunchAssist(float deltaTime)
        {
            // 補助の開始・入力解除による終了は、FixedUpdateの走行状態切り替えで管理する。
            if (!m_launchAssistActive)
            {
                return;
            }

            // 横滑り・上下移動も含む車体の速さで、補助の終了を判定する。
            const float speed = m_pRigidbody->GetVelocity().Length();
            if (!std::isfinite(speed) || speed >= LAUNCH_END_SPEED)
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
            const float speedProgress = std::clamp(speed / LAUNCH_END_SPEED, 0.0f, 1.0f);
            const float speedScale    = 1.0f - speedProgress * speedProgress * (3.0f - 2.0f * speedProgress);

            // 切り返し時も、新しく入力した駆動方向へ加速する。
            const bool isForward       = m_driveState.GetState() == State::CarDriveState::State::Forward;
            const float driveDirection = isForward ? 1.0f : -1.0f;
            const float acceleration   = driveDirection * LAUNCH_ACCELERATION * rampScale * speedScale;
            const auto forward         = m_pTransform->GetForward();

            // ACCELERATIONには加速度（m/s^2）を渡す。時間積分は物理側が行うのでdeltaTimeは掛けない。
            m_pRigidbody->AddForce(forward * acceleration, Component::ForceMode::ACCELERATION);
        }

        /// <summary>
        /// 走行状態に応じて、車の駆動力を徐々に立ち上げる。
        /// </summary>
        void Car::UpdateDriveForce(float deltaTime)
        {
            constexpr float ENGINE_FORCE            = 4000.0f;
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
        /// 車側で管理する駆動力・制動力を4輪へ配分する。
        /// </summary>
        void Car::ApplyWheelForces(float deltaTime)
        {
            constexpr float MAX_SPEED      = 25.0f;
            constexpr float BRAKE_FORCE    = 4400.0f;
            const auto bodyAngularVelocity = m_pRigidbody->GetAngularVelocity();
            const float wheelCount         = static_cast<float>(m_wheels.size());
            const float driveForce         = m_driveForce / wheelCount;
            const float brakeForce         = BRAKE_FORCE / wheelCount;

            for (const auto& wheel : m_wheels)
            {
                if (!wheel)
                {
                    continue;
                }

                if (m_driveState.GetState() == State::CarDriveState::State::Braking)
                {
                    wheel->ApplyBrakeForce(brakeForce, deltaTime, bodyAngularVelocity);
                }
                else
                {
                    wheel->ApplyDriveForce(driveForce, MAX_SPEED);
                }
            }
        }

        /// <summary>
        /// 接地中、ステアリング角に応じた旋回速度へ車体の回転を補助する。
        /// </summary>
        /// <param name="deltaTime">固定更新間隔（秒）</param>
        void Car::ApplyTurnAssist(float deltaTime)
        {
            // 物理計算できない時間間隔、または力で動かない車体には補助を加えない。
            if (!std::isfinite(deltaTime) || deltaTime <= 0.0f || m_pRigidbody->IsKinematic())
            {
                return;
            }

            // 車体の上方向に対して十分に上を向く接触法線だけを、車輪を支える接触とみなす。
            // Suspensionの固定更新より前なので、最新の接触情報を直接参照する。
            constexpr float MIN_SUPPORT_NORMAL_DOT = 0.5f;
            const auto bodyUp                      = m_pTransform->GetUp();
            std::size_t groundedWheelCount         = 0;
            for (const auto& wheel : m_wheels)
            {
                if (!wheel || !wheel->IsActive())
                {
                    continue;
                }

                const auto collider = wheel->GetCollider();
                if (collider && collider->FindSupportContact(bodyUp, MIN_SUPPORT_NORMAL_DOT))
                {
                    ++groundedWheelCount;
                }
            }
            if (groundedWheelCount == 0)
            {
                // 空中ではステアリングによる姿勢変更や回転の抑制を行わない。
                return;
            }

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
            const float groundScale = static_cast<float>(groundedWheelCount) / static_cast<float>(m_wheels.size());
            const float assistedAngularAcceleration = angularAcceleration * lowSpeedScale * groundScale;

            // ACCELERATIONには角加速度（rad/s^2）を渡す。車体の上下軸まわりにだけ作用させる。
            m_pRigidbody->AddTorque(bodyUp * assistedAngularAcceleration, Component::ForceMode::ACCELERATION);
        }

        /// <summary>
        /// 車体の横滑りを力で抑える。
        /// </summary>
        void Car::ApplyLateralGrip()
        {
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
        /// 左右の旋回入力に合わせて前輪のステアリング角を更新する内部関数
        /// </summary>
        /// <param name="steeringInput">左=-1、中央=0、右=1の操舵入力</param>
        /// <param name="deltaTime">固定更新間隔</param>
        void Car::UpdateWheelSteering(float steeringInput, float deltaTime)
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
            const float targetAngle = steeringInput * maxAngle;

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
