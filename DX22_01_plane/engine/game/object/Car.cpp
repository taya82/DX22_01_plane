#include "Car.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <string_view>

#include "Pole.h"
#include "engine/ShaderType.h"
#include "engine/game/component/BoxCollider.h"
#include "engine/game/component/MeshRenderer.h"
#include "engine/game/component/Rigidbody.h"
#include "engine/game/component/Suspension.h"
#include "engine/game/component/Transform.h"
#include "engine/game/component/WheelCollider.h"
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

            // ノード変換を頂点へ焼き込まないため、
            // モデルツール側で設定した各タイヤノードの原点を回転中心として使用する。
            constexpr std::array<WheelVisualInfo, 4> WHEELS = {
                WheelVisualInfo {"Monster Truck wheel front right"},
                WheelVisualInfo {"Monster Truck wheel rear right"},
                WheelVisualInfo {"Monster Truck wheel front left"},
                WheelVisualInfo {"Monster Truck wheel rear left"},
            };

            constexpr float MODEL_SCALE  = 0.01f;
            constexpr float WHEEL_RADIUS = 0.9f;
            constexpr float WHEEL_WIDTH  = 0.9f;
        }  // namespace

        Car::Car(Core::Layer layer) :
            GameObject(layer)
        {}

        Car::~Car() = default;

        //=======================================
        //初期化処理
        //=======================================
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

            // 3. Collider (当たり判定形状) 追加
            my::observer_ptr<Component::BoxCollider> mainCollider = AddComponent<Component::BoxCollider>();
            mainCollider->SetSize({3.0f, 2.0f, 5.5f});
            mainCollider->SetCenterOffset({0.0f, 2.3f, 0.0f});
            // 判定専用のタイヤは質量配分へ含めず、車体形状から重心と慣性を確定する。
            m_pRigidbody->RefreshMassAndInertia();

            // 車体に4つのWheelColliderを追加し、それぞれをサスペンションへ渡す。
            // WHEELSと同じ順序（前右、後右、前左、後左）で設定する。
            // 自然長と取付位置を従来値から同じだけ延ばし、最大900 mmのストロークを収容する。
            const Data::SuspensionTuningProfile defaultTuning;
            const auto createWheelSettings =
                [](const DSMath::Vector3& localAnchor, const Data::SuspensionAxleTuning& tuning)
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
            };
            const Component::Suspension::SettingsArray suspensionSettings = {
                createWheelSettings({1.8f, 1.6f, 1.7f}, defaultTuning.front),
                createWheelSettings({1.8f, 1.6f, -1.4f}, defaultTuning.rear),
                createWheelSettings({-1.8f, 1.6f, 1.7f}, defaultTuning.front),
                createWheelSettings({-1.8f, 1.6f, -1.4f}, defaultTuning.rear),
            };
            const Component::AntiRollSettings antiRollSettings {
                defaultTuning.antiRoll.frontStiffness,
                defaultTuning.antiRoll.rearStiffness,
                defaultTuning.antiRoll.maxForce,
            };
            for (std::size_t i = 0; i < m_wheelColliders.size(); ++i)
            {
                const auto& settings = suspensionSettings[i];
                auto collider        = AddComponent<Component::WheelCollider>();
                // 寸法は描画モデルのスケールを掛けない、物理空間の単位で指定する。
                collider->SetRadius(WHEEL_RADIUS);
                collider->SetWidth(WHEEL_WIDTH);
                m_wheelRestOffsets[i] = settings.localAnchor - DSMath::Vector3::UnitY * settings.restLength;
                collider->SetCenterOffset(m_wheelRestOffsets[i]);
                m_wheelColliders[i] = collider;
            }
            m_pSuspension = AddComponent<Component::Suspension>(m_wheelColliders, suspensionSettings, antiRollSettings);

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

        //=======================================
        //終了処理
        //=======================================
        void Car::Finalize()
        {
            GameObject::Finalize();
        }

        /// <summary>
        /// タイヤノードのインデックスを取得する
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

                m_wheelNodeIndices[i] = *nodeIndex;

                // ゲーム開始時は追加のローカル変換を適用しない。
                m_pMeshRenderer->SetNodeLocalMatrix(*nodeIndex, DSMath::Matrix::Identity);
            }
        }

        /// <summary>
        /// 車体前方の移動速度に合わせてタイヤを回転させる
        /// </summary>
        /// <param name="deltaTime">固定更新間隔</param>
        /// <param name="forwardSpeed">車体前方を正とした移動速度</param>
        void Car::UpdateWheelRotation(float deltaTime, float forwardSpeed)
        {
            // 角速度 = 移動速度 / タイヤ半径
            // 前進時にモデルのタイヤが転がる向きになるよう符号を反転する。
            constexpr float TWO_PI = 6.28318530717958647692f;

            m_wheelRotationAngle += (forwardSpeed / WHEEL_RADIUS) * deltaTime;
            m_wheelRotationAngle = std::remainder(m_wheelRotationAngle, TWO_PI);
        }

        /// <summary>
        /// 左右の旋回入力に合わせて前輪のステアリング角を更新する
        /// </summary>
        /// <param name="deltaTime">固定更新間隔</param>
        void Car::UpdateWheelSteering(float deltaTime)
        {
            constexpr float MAX_STEERING_ANGLE = DirectX::XMConvertToRadians(30.0f);
            constexpr float STEERING_SPEED     = DirectX::XMConvertToRadians(120.0f);

            float targetAngle = 0.0f;

            if (m_turnState == LeftRightState::LEFT)
            {
                targetAngle = -MAX_STEERING_ANGLE;
            }
            else if (m_turnState == LeftRightState::RIGHT)
            {
                targetAngle = MAX_STEERING_ANGLE;
            }

            const float maxAngleChange  = STEERING_SPEED * deltaTime;
            const float angleDifference = targetAngle - m_wheelSteeringAngle;

            m_wheelSteeringAngle += std::clamp(angleDifference, -maxAngleChange, maxAngleChange);
        }

        /// <summary>
        /// 操作していない車が、サスペンション力の水平成分で徐々に動くのを防ぐ
        /// </summary>
        /// <param name="deltaTime">固定更新間隔</param>
        void Car::ApplyIdleAutoHold(float deltaTime)
        {
            if (!m_pTransform || !m_pRigidbody || !m_pSuspension || deltaTime <= 0.0f || m_moveState != State::IDLE)
            {
                return;
            }

            // 着地時だけ駐車ブレーキとして働かせ、ジャンプ中の速度は変更しない。
            constexpr std::size_t MINIMUM_GROUNDED_WHEELS = 2;
            if (m_pSuspension->GetGroundedWheelCount() < MINIMUM_GROUNDED_WHEELS)
            {
                return;
            }

            // 車体のピッチ角に影響されない、地面上の前後方向を使う。
            DSMath::Vector3 groundForward = m_pTransform->GetForward();
            groundForward.y               = 0.0f;
            if (groundForward.LengthSquared() <= 0.000001f)
            {
                return;
            }
            groundForward.Normalize();

            DSMath::Vector3 velocity = m_pRigidbody->GetVelocity();
            const float forwardSpeed = velocity.Dot(groundForward);

            // 走行中の惰性は残し、微速域に入ったときだけオートホールドする。
            constexpr float AUTO_HOLD_MAX_SPEED = 0.5f;
            if (std::abs(forwardSpeed) > AUTO_HOLD_MAX_SPEED)
            {
                return;
            }

            constexpr float MAX_BRAKE_FORCE = 8000.0f;
            const float brakeForce =
                std::clamp(-forwardSpeed * m_pRigidbody->GetMass() / deltaTime, -MAX_BRAKE_FORCE, MAX_BRAKE_FORCE);
            m_pRigidbody->AddForce(groundForward * brakeForce);

            // PhysXの計算誤差程度の速度は明示的に0にし、微振動による往復を防ぐ。
            constexpr float STOP_SPEED = 0.03f;
            if (std::abs(forwardSpeed) <= STOP_SPEED)
            {
                velocity -= groundForward * forwardSpeed;
                m_pRigidbody->SetVelocity(velocity);
            }
        }

        /// <summary>
        /// タイヤノードのローカル原点を基準に回転させ、
        /// 前輪のステアリングとサスペンション移動も同時に適用する
        /// </summary>
        void Car::ApplyWheelTransforms()
        {
            if (!m_pMeshRenderer)
            {
                return;
            }

            // 頂点へノード変換を焼き込んでいないため、
            // モデルツール側で設定したタイヤノードの原点を中心にそのまま回転できる。
            for (std::size_t i = 0; i < m_wheelNodeIndices.size(); ++i)
            {
                const std::size_t nodeIndex = m_wheelNodeIndices[i];

                if (nodeIndex == INVALID_NODE_INDEX)
                {
                    continue;
                }

                // WHEELSの0番と2番が前輪。
                const bool isFrontWheel   = (i == 0 || i == 2);
                DSMath::Matrix wheelLocal = DSMath::Matrix::CreateRotationX(m_wheelRotationAngle);
                if (isFrontWheel)
                {
                    wheelLocal *= DSMath::Matrix::CreateRotationY(m_wheelSteeringAngle);
                }
                wheelLocal *= DSMath::Matrix::CreateTranslation(0.0f, m_wheelSuspensionOffsets[i], 0.0f);

                m_pMeshRenderer->SetNodeLocalMatrix(nodeIndex, wheelLocal);
            }
        }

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
            }

            GameObject::Update();
        }

        void Car::FixedUpdate()
        {
            if (!m_pTransform || !m_pRigidbody)
            {
                return;
            }

            const float dt = Utility::Timer::FIXED_DELTA_TIME;

            // 速度情報はRigidbodyから取得
            DSMath::Vector3 velocity = m_pRigidbody->GetVelocity();

            // 入力ではなく実際の前後速度を使うため、惰性走行でも回転する。
            DSMath::Vector3 forward = m_pTransform->GetForward();
            UpdateWheelRotation(dt, velocity.Dot(forward));
            UpdateWheelSteering(dt);

            constexpr float MAX_SPEED = 10.0f;
            if (velocity.LengthSquared() > MAX_SPEED * MAX_SPEED)
            {
                velocity.Normalize();
                velocity *= MAX_SPEED;
                m_pRigidbody->SetVelocity(velocity);
            }

            // ---------------------------------------------------------
            // アクセル / ブレーキ (W / S)
            // ---------------------------------------------------------
            constexpr float ENGINE_POWER    = 1800.0f;  // 250 kgの車重に合わせたゲーム向けの加速力
            const bool gameplayInputBlocked = API::Input().IsGameplayInputBlocked();

            if (!gameplayInputBlocked && m_moveState == State::FORWARD)
            {
                m_pRigidbody->AddForce(forward * ENGINE_POWER);
            }
            else if (!gameplayInputBlocked && m_moveState == State::BACKWARD)
            {
                m_pRigidbody->AddForce(forward * -ENGINE_POWER);
            }

            // ---------------------------------------------------------
            // ステアリング操作 (A / D で回転)
            // ---------------------------------------------------------
            constexpr float MIN_STEERING_SPEED = 1.6f;
            constexpr float MAX_YAW_SPEED      = DirectX::XMConvertToRadians(85.0f);
            constexpr float YAW_RESPONSE       = 1000.0f;
            constexpr float MAX_YAW_TORQUE     = 1500.0f;

            float steeringInput = 0.0f;
            if (!gameplayInputBlocked && m_turnState == LeftRightState::LEFT)
            {
                steeringInput = -1.0f;
            }
            else if (!gameplayInputBlocked && m_turnState == LeftRightState::RIGHT)
            {
                steeringInput = 1.0f;
            }

            const float horizontalSpeed = m_pRigidbody->GetHorizontalVelocity().Length();
            float targetYawSpeed        = 0.0f;

            if (horizontalSpeed > MIN_STEERING_SPEED)
            {
                // 後退時は同じハンドル入力でも旋回方向を反転する。
                const float dirSign = (forward.Dot(velocity) >= 0.0f) ? 1.0f : -1.0f;
                targetYawSpeed      = steeringInput * MAX_YAW_SPEED * dirSign;
            }

            const DSMath::Vector3 up    = m_pTransform->GetUp();
            const float currentYawSpeed = m_pRigidbody->GetAngularVelocity().Dot(up);
            const float yawSpeedError   = targetYawSpeed - currentYawSpeed;
            const float yawTorque       = std::clamp(yawSpeedError * YAW_RESPONSE, -MAX_YAW_TORQUE, MAX_YAW_TORQUE);

            m_pRigidbody->AddTorque(up * yawTorque);

            // ---------------------------------------------------------
            // 車の横滑りを抑える
            // ---------------------------------------------------------
            DSMath::Vector3 right = m_pTransform->GetRight();  // 車の右方向ベクトル

            // 内積を使って「横方向の速度成分」だけを取り出す
            float driftSpeed = velocity.Dot(right);

            // 横滑りを打ち消す力を加える
            // 横に滑っている速度の逆方向に力を加えることでグリップさせる
            constexpr float GRIP_FACTOR = 2000.0f;  // グリップ力の調整用定数

            DSMath::Vector3 frictionForce = -right * driftSpeed * GRIP_FACTOR;
            m_pRigidbody->AddForce(frictionForce);

            // スイープ前に前輪の当たり判定へ操舵角を反映する。
            const auto steeringRotation =
                DSMath::Quaternion::CreateFromAxisAngle(DSMath::Vector3::UnitY, m_wheelSteeringAngle);
            for (std::size_t i : {std::size_t(0), std::size_t(2)})
            {
                if (m_wheelColliders[i])
                {
                    m_wheelColliders[i]->SetRotationOffset(steeringRotation);
                }
            }

            GameObject::FixedUpdate();

            // Suspension::FixedUpdateで更新された接地状態を使って停止保持する。
            ApplyIdleAutoHold(dt);

            // コライダーの実際の移動量(m)を描画モデルのローカル単位へ変換する。
            for (std::size_t i = 0; i < m_wheelSuspensionOffsets.size(); ++i)
            {
                if (m_wheelColliders[i])
                {
                    m_wheelSuspensionOffsets[i] =
                        (m_wheelColliders[i]->GetCenterOffset().y - m_wheelRestOffsets[i].y) / MODEL_SCALE;
                }
            }
            ApplyWheelTransforms();
        }
    }  // namespace Object
}  // namespace Game
