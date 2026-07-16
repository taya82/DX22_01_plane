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
#include "engine/game/component/SphereCollider.h"
#include "engine/game/component/Transform.h"
#include "ground.h"

// API
#include "engine/api/AudioManagerAPI.h"
#include "engine/api/InputManagerAPI.h"
#include "engine/api/MeshManagerAPI.h"
#include "engine/api/ShaderManagerAPI.h"
#include "engine/api/TimerAPI.h"

namespace DSMath = DirectX::SimpleMath;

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
}  // namespace

namespace Game
{
    namespace Object
    {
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

            m_pTransform->SetPosition(0.0f, 15.0f, 0.0f);
            m_pTransform->SetScale(0.01f, 0.01f, 0.01f);

            //3Dモデルデータ
            std::u8string modelFile = u8"assets/model/car/MonsterTruck.fbx";
            std::string tmpStr1(reinterpret_cast<const char*>(modelFile.c_str()), modelFile.size());
            //テクスチャディレクトリ
            std::string texDirectory = "assets/model/car";

            std::shared_ptr<const Graphics::Assets::MeshAsset> mesh = API::Mesh().LoadStaticMesh(tmpStr1, texDirectory, true);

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
            m_pRigidbody->SetMass(50.0f);  // ゴルフボールの質量(kg)
            m_pRigidbody->SetDrag(0.1f);   // 空気抵抗+転がり抵抗（調整が必要）
            m_pRigidbody->SetUseGravity(false);

            // 3. Collider (当たり判定形状) 追加
            my::observer_ptr<Component::BoxCollider> mainCollider = AddComponent<Component::BoxCollider>();
            mainCollider->SetSize({3.0f, 2.0f, 5.5f});
            mainCollider->SetCenterOffset({0.0f, 2.3f, 0.0f});

            for (int i = 0; i < 4; i++)
            {
                my::observer_ptr<Component::SphereCollider> wheelCollider = AddComponent<Component::SphereCollider>();
                wheelCollider->SetRadius(0.9f);
                float xOffset = (i < 2) ? -1.5f : 1.5f;       // 左右のオフセット
                float zOffset = (i % 2 == 0) ? -1.4f : 1.7f;  // 前後のオフセット
                wheelCollider->SetCenterOffset({xOffset, 0.7f, zOffset});
                wheelCollider->SetRestitution(0.0f);
                wheelCollider->SetDynamicFriction(0.25f);
            }

            // トリガーの設定
            mainCollider->onTriggerEnter = [this](my::observer_ptr<Game::Component::Collider> other)
            {
                // 相手がトリガー（IsTrigger == true）でなければ無視
                if (!other->IsTrigger())
                {
                    return;
                }

                // 相手の親オブジェクトを取得
                my::observer_ptr<GameObject> hitObject = other->owner();
                if (!hitObject)
                {
                    return;
                }

                // 3. シーン内の Pole（カップ）をすべて取得
                std::vector<my::observer_ptr<Pole>> poles = FindAll<Pole>();

                // アドレス比較判定
                // 「当たった相手」が「Poleリストの中のどれか」と一致するか確認
                for (const auto& pole : poles)
                {
                    if (hitObject == pole)
                    {
                        // 一致した = カップに当たった！
                        this->m_state++;
                        pole->Destroy();

                        API::Audio().Play("GetSE01");

                        // 見つかったのでループ終了
                        return;
                    }
                }
            };

            if (auto ground = FindByName<Ground>("ground"))
            {
                std::cout << "Groundが見つかった" << std::endl;
            }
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
                (void)m_pMeshRenderer->SetNodeLocalMatrix(*nodeIndex, DSMath::Matrix::Identity);
            }
        }

        /// <summary>
        /// タイヤをサイン波で上下させるテスト処理
        /// </summary>
        /// <param name="deltaTime">固定更新間隔</param>
        void Car::UpdateWheelTest(float deltaTime)
        {
            m_wheelTestTime += deltaTime;

            // タイヤノードのローカル空間上での移動量。
            // 初期ノード変換のスケールも反映されるため、モデルツール側の単位で指定する。
            constexpr float AMPLITUDE      = 30.0f;
            constexpr float ANGULAR_SPEED = 2.0f;

            m_wheelSuspensionOffset = std::sin(m_wheelTestTime * ANGULAR_SPEED) * AMPLITUDE;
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
            constexpr float WHEEL_RADIUS = 0.9f;
            constexpr float TWO_PI       = 6.28318530717958647692f;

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
            const DSMath::Matrix rearWheelLocal =
                DSMath::Matrix::CreateRotationX(m_wheelRotationAngle)
                * DSMath::Matrix::CreateTranslation(0.0f, m_wheelSuspensionOffset, 0.0f);

            const DSMath::Matrix frontWheelLocal =
                DSMath::Matrix::CreateRotationX(m_wheelRotationAngle)
                * DSMath::Matrix::CreateRotationY(m_wheelSteeringAngle)
                * DSMath::Matrix::CreateTranslation(0.0f, m_wheelSuspensionOffset, 0.0f);

            for (std::size_t i = 0; i < m_wheelNodeIndices.size(); ++i)
            {
                const std::size_t nodeIndex = m_wheelNodeIndices[i];

                if (nodeIndex == INVALID_NODE_INDEX)
                {
                    continue;
                }

                // WHEELSの0番と2番が前輪。
                const bool isFrontWheel = (i == 0 || i == 2);
                (void)m_pMeshRenderer->SetNodeLocalMatrix(nodeIndex, isFrontWheel ? frontWheelLocal : rearWheelLocal);
            }
        }

        void Car::Update()
        {
            m_moveState = State::IDLE;
            m_turnState = LeftRightState::IDLE;

            if (API::Input().GetKeyPress(VK_W))
            {
                m_moveState = State::FORWARD;
            }
            else if (API::Input().GetKeyPress(VK_S))
            {
                m_moveState = State::BACKWARD;
            }

            if (API::Input().GetKeyPress(VK_A))
            {
                m_turnState = LeftRightState::LEFT;
            }
            if (API::Input().GetKeyPress(VK_D))
            {
                m_turnState = LeftRightState::RIGHT;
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

            // タイヤだけを上下させる描画テスト
            UpdateWheelTest(dt);

            // 速度情報はRigidbodyから取得
            DSMath::Vector3 velocity = m_pRigidbody->velocity();

            // 入力ではなく実際の前後速度を使うため、惰性走行でも回転する。
            DSMath::Vector3 forward = m_pTransform->forward();
            UpdateWheelRotation(dt, velocity.Dot(forward));
            UpdateWheelSteering(dt);
            ApplyWheelTransforms();

            constexpr float MAX_SPEED = 10.0f;
            if (velocity.LengthSquared() > MAX_SPEED * MAX_SPEED)
            {
                velocity.Normalize();
                velocity *= MAX_SPEED;
            }

            // ---------------------------------------------------------
            // アクセル / ブレーキ (W / S)
            // ---------------------------------------------------------
            constexpr float ENGINE_POWER = 500.0f;  // エンジンパワー

            if (m_moveState == State::FORWARD)
            {
                m_pRigidbody->AddForce(forward * ENGINE_POWER);
            }
            else if (m_moveState == State::BACKWARD)
            {
                m_pRigidbody->AddForce(forward * -ENGINE_POWER);
            }

            // ---------------------------------------------------------
            // ステアリング操作 (A / D で回転)
            // ---------------------------------------------------------
            float turnSpeed = 400.0f;  // 旋回速度

            if (m_pRigidbody->horizontalVelocity().Length() > 1.6f)
            {
                // 前進 / 後退を判定する
                float dot     = forward.Dot(velocity);
                float dirSign = (dot >= 0.0f) ? 1.0f : -1.0f;

                if (m_turnState == LeftRightState::LEFT)
                {
                    m_pRigidbody->AddTorque(DSMath::Vector3::Up * -turnSpeed * dirSign);
                }
                if (m_turnState == LeftRightState::RIGHT)
                {
                    m_pRigidbody->AddTorque(DSMath::Vector3::Up * turnSpeed * dirSign);
                }
            }

            // ---------------------------------------------------------
            // 車の横滑りを抑える
            // ---------------------------------------------------------
            DSMath::Vector3 right = m_pTransform->right();  // 車の右方向ベクトル

            // 内積を使って「横方向の速度成分」だけを取り出す
            float driftSpeed = velocity.Dot(right);

            // 横滑りを打ち消す力を加える
            // 横に滑っている速度の逆方向に力を加えることでグリップさせる
            constexpr float GRIP_FACTOR = 2000.0f;  // グリップ力の調整用定数

            DSMath::Vector3 frictionForce = -right * driftSpeed * GRIP_FACTOR;
            m_pRigidbody->AddForce(frictionForce);

            GameObject::FixedUpdate();
        }
    }  // namespace Object
}  // namespace Game