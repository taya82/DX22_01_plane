#include "Ground.h"

#include "engine/ShaderType.h"
#include "engine/StandardVertex.h"
#include "engine/game/component/BoxCollider.h"
#include "engine/game/component/MeshRenderer.h"
#include "engine/game/component/Rigidbody.h"
#include "engine/game/component/Transform.h"

// API
#include "engine/api/MeshManagerAPI.h"
#include "engine/api/PhysicsManagerAPI.h"
#include "engine/api/ShaderManagerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        Ground::Ground(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            GameObject(layer, scene),
            m_sizeX(40),
            m_sizeY(40)
        {}

        Ground::~Ground() = default;

        //=======================================
        //初期化処理
        //=======================================
        void Ground::OnAwake()
        {
            GameObject::OnAwake();

            m_pMeshRenderer = AddComponent<Component::MeshRenderer>();

            //m_pTransform->SetPosition(0.0f, -100.0f, 0.0f);
            m_pTransform->SetScale(500.0f, 2.0f, 500.0f);

            auto rigidbody = AddComponent<Component::Rigidbody>();
            rigidbody->SetUseGravity(false);
            rigidbody->SetKinematic(true);

            auto collider = AddComponent<Component::BoxCollider>();
            collider->SetSize({500.0f, 2.0f, 500.0f});

            //3Dモデルデータ
            std::u8string modelFile = u8"assets/model/terrain/terrain.obj";
            std::string tmpStr1(reinterpret_cast<const char*>(modelFile.c_str()), modelFile.size());
            //テクスチャディレクトリ
            std::string texDirectory = "assets/model/terrain";

            std::shared_ptr<const Graphics::Assets::MeshAsset> mesh = API::Mesh().CreateBoxMesh();

            if (!mesh)
            {
                return;
            }

            // メッシュとマテリアルをセット
            m_pMeshRenderer->SetShader(
                API::Shader().Load(Graphics::Assets::ShaderType::Vertex, "assets/shader/vs/VS_Standard.hlsl"));
            m_pMeshRenderer->SetShader(
                API::Shader().Load(Graphics::Assets::ShaderType::Pixel, "assets/shader/ps/PS_PhongShading.hlsl"));
            m_pMeshRenderer->SetMesh(std::move(mesh));
        }

        //=======================================
        //終了処理
        //=======================================
        void Ground::OnDestroy()
        {
            Deactivation();
            GameObject::OnDestroy();
        }

        //=======================================
        //更新処理
        //=======================================
        void Ground::Update()
        {
            GameObject::Update();
        }

        // 頂点情報を取得
        std::vector<Graphics::Data::StandardVertex> Ground::GetVertices()
        {
            //std::cout << "Ground::GetVertices() called." << std::endl;
            std::vector<Graphics::Data::StandardVertex> res;
            return res;

            //if (!m_pModel)
            //{
            //    return res;
            //}

            //my::observer_ptr<Graphics::Model::Part> groundPart;
            //if (!groundPart)
            //{
            //    groundPart = m_pModel->part("Ground");
            //}

            //if (!groundPart->mesh)
            //{
            //    return res;
            //}

            //const std::vector<Graphics::Vertex3D>& vertices = groundPart->mesh->vertices();

            //if (vertices.empty())
            //{
            //    std::cout << "Groundの頂点データが見つかりませんでした。Poleの位置を設定できません。" << std::endl;
            //}

            //res.resize(vertices.size());

            //// トランスフォーム情報を取得
            //if (!m_pTransform)
            //{
            //    return res;
            //}

            //DSMath::Matrix worldmtx = m_pTransform->worldMatrix();

            //for (int i = 0; i < vertices.size(); i++)
            //{
            //    res[i].position = DSMath::Vector3::Transform(vertices[i].position, worldmtx);
            //    res[i].normal   = DSMath::Vector3::Transform(vertices[i].normal, worldmtx);
            //    res[i].color    = vertices[i].color;
            //    res[i].uv       = vertices[i].uv;
            //}

            //return res;
        }
    }  // namespace Object
}  // namespace Game