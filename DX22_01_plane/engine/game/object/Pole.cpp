#include "Pole.h"

#include "Ground.h"
#include "engine/ShaderType.h"
#include "engine/game/component/BoxCollider.h"
#include "engine/game/component/MeshRenderer.h"
#include "engine/game/component/Transform.h"
#include "engine/game/math/Collision.h"
#include "engine/utility/RandomGenerator.h"

// API
#include "engine/api/MeshManagerAPI.h"
#include "engine/api/ShaderManagerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        Pole::Pole(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            GameObject(layer, scene),
            m_collisionFg(false)
        {}

        Pole::~Pole() = default;

        //=======================================
        // 初期化処理
        //=======================================
        void Pole::OnAwake()
        {
            GameObject::OnAwake();

            m_pMeshRenderer = AddComponent<Component::MeshRenderer>();

            m_pTransform->SetScale(10.0f, 10.0f, 10.0f);

            // 3Dモデルデータ
            std::u8string modelFile = u8"assets/model/golf_pole/golf_pole_NO_HOLE.obj";
            std::string tmpStr1(reinterpret_cast<const char*>(modelFile.c_str()), modelFile.size());
            // テクスチャディレクトリ
            std::string texDirectory = "assets/model/golf_pole";

            std::shared_ptr<const Graphics::Assets::MeshAsset> mesh =
                API::Mesh().LoadStaticMesh(tmpStr1, texDirectory, true);

            // メッシュとマテリアルをセット
            m_pMeshRenderer->SetShader(
                API::Shader().Load(Graphics::Assets::ShaderType::Vertex, "assets/shader/vs/VS_Standard.hlsl"));
            m_pMeshRenderer->SetShader(
                API::Shader().Load(Graphics::Assets::ShaderType::Pixel, "assets/shader/ps/PS_PhongShading.hlsl"));
            m_pMeshRenderer->SetMesh(std::move(mesh));

            auto collider = AddComponent<Component::BoxCollider>();
            collider->SetTrigger(true);
            collider->SetSize({6.0f, 30.0f, 6.0f});
            collider->SetCenterOffset({0.0f, 12.0f, 0.0f});

            float num1 = Utility::RandomGenerator::GetRandomFloat(-1000.0f, 1000.0f);
            float num2 = Utility::RandomGenerator::GetRandomFloat(-1000.0f, 1000.0f);

            //SetPosition(num1, -15.0f, num2);
            //m_pTransform->SetPosition(num1, -18.0f, num2);
        }

        //=======================================
        // 更新処理
        //=======================================
        void Pole::Update()
        {
            GameObject::Update();
        }

        //=======================================
        // 終了処理
        //=======================================
        void Pole::OnDestroy()
        {
            Deactivation();
            GameObject::OnDestroy();
        }

        //位置の設定
        void Pole::SetPosition(float x, float y, float z)
        {
            DSMath::Vector3 p = {x, y, z};
            SetPosition(p);
        }

        void Pole::SetPosition(DSMath::Vector3 pos)
        {
            //if (!m_pTransform)
            //{
            //    return;
            //}

            //m_pTransform->SetPosition(pos);

            //// Y座標を地形に合わせて変更

            //// Groundの頂点データを取得
            //my::observer_ptr<Scene::BaseScene> currentScene = API::Scene().currentScene();

            //// 3. シーンが取得できなかったら（nullptrなら）ここで処理を中断する
            //if (currentScene == nullptr)
            //{
            //    return;  // シーンがないので地面判定もできない
            //}

            //// 4. シーンが有効な場合のみ、Groundオブジェクトを取得
            //std::vector<my::observer_ptr<Ground>> grounds = currentScene->FindGameObjects<Ground>();

            //if (grounds.empty())
            //{
            //    std::cout << "Groundオブジェクトが見つかりませんでした。Poleの位置を設定できません。" << std::endl;
            //}

            //std::vector<Graphics::Vertex3D> vertices;
            //for (auto& g : grounds)  // Groundオブジェクトの数ループ
            //{
            //    std::vector<Graphics::Vertex3D> vecs = g->GetVertices();
            //    for (auto& v : vecs)  // 頂点の数ループ
            //    {
            //        vertices.emplace_back(v);
            //    }
            //}

            //if (vertices.empty())
            //{
            //    std::cout << "Groundの頂点データが見つかりませんでした。Poleの位置を設定できません。" << std::endl;
            //}

            //// 線分とポリゴンの当たり判定
            //for (int i = 0; i < vertices.size(); i += 3)
            //{
            //    // 三角形ポリゴン
            //    Math::Polygon collisionPolygon = {vertices[i + 0].position,
            //                                      vertices[i + 1].position,
            //                                      vertices[i + 2].position};

            //    DSMath::Vector3 cp;  // 接触点

            //    Math::Line line = {m_pTransform->position(), DSMath::Vector3(0, 1, 0)};
            //    if (Math::CheckHit(line, collisionPolygon, cp))
            //    {
            //        auto currentPos = m_pTransform->position();
            //        currentPos.y    = cp.y;  // 接触点のちょっとだけ上をPoleのY座標とする
            //        m_pTransform->SetPosition(currentPos);
            //    }
            //}
        }
    }  // namespace Object
}  // namespace Game