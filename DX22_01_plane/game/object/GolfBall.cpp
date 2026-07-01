#include "GolfBall.h"

#include "Pole.h"
#include "ShaderType.h"
#include "game/component/BoxCollider.h"
#include "game/component/MainCamera.h"
#include "game/component/MeshRenderer.h"
#include "game/component/Rigidbody.h"
#include "game/component/SphereCollider.h"
#include "game/component/Transform.h"
#include "game/scene/SceneCameras.h"
#include "game/scene/SceneObjects.h"
#include "game/scene/SceneTypes.h"

// API
#include "api/AudioManagerAPI.h"
#include "api/InputManagerAPI.h"
#include "api/MeshManagerAPI.h"
#include "api/ShaderManagerAPI.h"
#include "api/TimerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        GolfBall::GolfBall(Core::Layer layer) :
            GameObject(layer)
        {}

        GolfBall::~GolfBall() = default;

        //=======================================
        //初期化処理
        //=======================================
        void GolfBall::Initialize()
        {
            GameObject::Initialize();

            m_pMeshRenderer = AddComponent<Component::MeshRenderer>();

            m_pTransform->SetPosition(0.0f, 100.0f, 0.0f);
            m_pTransform->SetScale(7.0f, 7.0f, 7.0f);

            //3Dモデルデータ
            std::u8string modelFile = u8"assets/model/car/Car.obj";
            std::string tmpStr1(reinterpret_cast<const char*>(modelFile.c_str()), modelFile.size());
            //テクスチャディレクトリ
            std::string texDirectory = "assets/model/car";

            std::shared_ptr<const Graphics::Assets::MeshAsset> mesh =
                API::Mesh().LoadStaticMesh(tmpStr1, texDirectory, true);

            // メッシュとマテリアルをセット
            m_pMeshRenderer->SetShader(
                API::Shader().Load(Graphics::Assets::ShaderType::Vertex, "shader/VS_Standard.hlsl"));
            m_pMeshRenderer->SetShader(
                API::Shader().Load(Graphics::Assets::ShaderType::Pixel, "shader/PS_PhongShading.hlsl"));
            m_pMeshRenderer->SetMesh(std::move(mesh));

            // 2. Rigidbody (物理) 追加
            m_pRigidbody = AddComponent<Component::Rigidbody>();
            m_pRigidbody->SetMass(500.0f);  // ゴルフボールの質量(kg)
            m_pRigidbody->SetDrag(0.1f);    // 空気抵抗+転がり抵抗（調整が必要）
            m_pRigidbody->SetUseGravity(true);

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
                wheelCollider->SetRestitution(0.2f);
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

                std::vector<my::observer_ptr<Pole>> poles = Scene::SceneObjects::FindAll<Pole>(Scene::GAME_SCENE);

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
        }

        //=======================================
        //終了処理
        //=======================================
        void GolfBall::Finalize()
        {
            GameObject::Finalize();
        }

        void GolfBall::Update()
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

        void GolfBall::LateUpdate()
        {
            // 現在有効なカメラを取得
            my::observer_ptr cam = Scene::SceneCameras::Find<Game::Component::MainCamera>(Scene::GAME_SCENE, "car");

            //カメラのターゲットにする
            if (cam)
            {
                cam->SetLookAt(m_pTransform->position());
                cam->SetTargetAngle(m_pTransform->rotation().y);
            }

            GameObject::LateUpdate();
        }

        void GolfBall::FixedUpdate()
        {
            if (!m_pTransform)
            {
                return;
            }

            // 速度情報はRigidbodyから取得
            DSMath::Vector3 velocity = m_pRigidbody->velocity();

            constexpr float maxSpeed = 10.0f;
            if (velocity.LengthSquared() > maxSpeed * maxSpeed)
            {
                velocity.Normalize();
                velocity *= maxSpeed;
            }

            float dt = Utility::Timer::FIXED_DELTA_TIME;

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
            float turnSpeed = 20000.0f;  // 旋回速度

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