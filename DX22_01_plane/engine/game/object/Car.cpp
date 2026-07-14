#include "Car.h"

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
    constexpr std::array<std::string_view, 4> kWheelMeshNames = {
        "Monster Truck wheel front right",
        "Monster Truck wheel rear right",
        "Monster Truck wheel front left",
        "Monster Truck wheel rear left",
    };
}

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

            m_pTransform->SetPosition(0.0f, 100.0f, 0.0f);
            m_pTransform->SetScale(0.07f, 0.07f, 0.07f);

            //3Dモデルデータ
            std::u8string modelFile = u8"assets/model/car/MonsterTruck.fbx";
            std::string tmpStr1(reinterpret_cast<const char*>(modelFile.c_str()), modelFile.size());
            //テクスチャディレクトリ
            std::string texDirectory = "assets/model/car";

            std::shared_ptr<const Graphics::Assets::MeshAsset> mesh =
                API::Mesh().LoadStaticMesh(tmpStr1, texDirectory);

            // メッシュとマテリアルをセット
            m_pMeshRenderer->SetShader(
                API::Shader().Load(Graphics::Assets::ShaderType::Vertex, "assets/shader/vs/VS_Standard.hlsl"));
            m_pMeshRenderer->SetShader(
                API::Shader().Load(Graphics::Assets::ShaderType::Pixel, "assets/shader/ps/PS_PhongShading.hlsl"));
            m_pMeshRenderer->SetMesh(std::move(mesh));

            // タイヤのサブセット番号を取得する
            InitializeWheelTest();

            // 2. Rigidbody (物理) 追加
            m_pRigidbody = AddComponent<Component::Rigidbody>();
            m_pRigidbody->SetMass(500.0f);  // ゴルフボールの質量(kg)
            m_pRigidbody->SetDrag(0.1f);    // 空気抵抗+転がり抵抗（調整が必要）
            m_pRigidbody->SetUseGravity(false);

            // 3. Collider (当たり判定形状) 追加
            my::observer_ptr<Component::BoxCollider> mainCollider = AddComponent<Component::BoxCollider>();
            mainCollider->SetSize({15.0f, 7.0f, 27.0f});
            mainCollider->SetCenterOffset({0.0f, 5.0f, 0.0f});

            for (int i = 0; i < 4; i++)
            {
                my::observer_ptr<Component::SphereCollider> wheelCollider = AddComponent<Component::SphereCollider>();
                wheelCollider->SetRadius(3.0f);
                float xOffset = (i < 2) ? -6.0f : 6.0f;         // 左右のオフセット
                float zOffset = (i % 2 == 0) ? -10.0f : 10.0f;  // 前後のオフセット
                wheelCollider->SetCenterOffset({xOffset, 1.0f, zOffset});
                wheelCollider->SetRestitution(0.01f);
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
        /// タイヤのサブセット名を確認する
        /// </summary>
        void Car::InitializeWheelTest()
        {
            if (!m_pMeshRenderer)
            {
                return;
            }

            for (const std::string_view wheelName : kWheelMeshNames)
            {
                // 名前指定版は、同じノード名を持つすべてのサブセットへ適用する。
                if (!m_pMeshRenderer->SetSubsetLocalMatrix(
                        wheelName,
                        DSMath::Matrix::Identity))
                {
                    std::cout << "タイヤのサブセットが見つかりません: "
                              << wheelName
                              << std::endl;
                }
            }
        }

        /// <summary>
        /// タイヤをサイン波で上下させるテスト処理
        /// </summary>
        /// <param name="deltaTime">固定更新間隔</param>
        void Car::UpdateWheelTest(float deltaTime)
        {
            if (!m_pMeshRenderer)
            {
                return;
            }

            m_wheelTestTime += deltaTime;

            // モデル空間上での移動量。
            // CarのScaleが0.07なので、実際のワールド移動量はこの値の0.07倍になる。
            constexpr float kAmplitude    = 10.0f;
            constexpr float kAngularSpeed = 2.0f;

            const float offsetY = std::sin(m_wheelTestTime * kAngularSpeed) * kAmplitude;
            const DSMath::Matrix wheelLocal =
                DSMath::Matrix::CreateTranslation(0.0f, offsetY, 0.0f);

            for (const std::string_view wheelName : kWheelMeshNames)
            {
                (void)m_pMeshRenderer->SetSubsetLocalMatrix(wheelName, wheelLocal);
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

            constexpr float maxSpeed = 10.0f;
            if (velocity.LengthSquared() > maxSpeed * maxSpeed)
            {
                velocity.Normalize();
                velocity *= maxSpeed;
            }

            // ---------------------------------------------------------
            // アクセル / ブレーキ (W / S)
            // ---------------------------------------------------------
            DSMath::Vector3 forward     = m_pTransform->forward();  // 車の前方ベクトル
            constexpr float enginePower = 100000.0f;                // エンジンパワー

            if (m_moveState == State::FORWARD)
            {
                m_pRigidbody->AddForce(forward * enginePower);
            }
            else if (m_moveState == State::BACKWARD)
            {
                m_pRigidbody->AddForce(forward * -enginePower);
            }

            // ---------------------------------------------------------
            // ステアリング操作 (A / D で回転)
            // ---------------------------------------------------------
            float turnSpeed = 40000.0f;  // 旋回速度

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
            constexpr float gripFactor = 2000.0f;  // グリップ力の調整用定数

            DSMath::Vector3 frictionForce = -right * driftSpeed * gripFactor;
            m_pRigidbody->AddForce(frictionForce);

            GameObject::FixedUpdate();
        }
    }  // namespace Object
}  // namespace Game
