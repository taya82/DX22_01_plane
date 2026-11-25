#include "Ground.h"

#include "engine/ShaderType.h"
#include "engine/game/component/BoxCollider.h"
#include "engine/game/component/DesertRenderer.h"
#include "engine/game/component/MeshCollider.h"
#include "engine/game/component/Rigidbody.h"
#include "engine/game/component/SandDustRenderer.h"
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
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="layer">レイヤー</param>
        /// <param name="scene">所属しているシーン</param>
        Ground::Ground(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            GameObject(layer, scene)
        {}

        /// <summary>
        /// 初期化処理
        /// </summary>
        void Ground::OnAwake()
        {
            GameObject::OnAwake();

            m_pTransform->SetPosition(0.0f, 0.0f, 0.0f);
            m_pTransform->SetScale(0.01f, 0.01f, 0.01f);

            //3Dモデルデータ
            std::u8string modelFile = u8"assets/model/terrain/Desert.fbx";
            std::string tmpStr1(reinterpret_cast<const char*>(modelFile.c_str()), modelFile.size());
            //テクスチャディレクトリ
            std::string texDirectory = "assets/model/terrain";

            std::shared_ptr<const Graphics::Assets::MeshAsset> mesh = API::Mesh().LoadStaticMesh(tmpStr1, texDirectory, true);

            if (!mesh)
            {
                return;
            }

            // ファイルの単位をCooking前に変換する。描画側の0.01倍と大きさを揃える。
            System::Physics::CollisionMeshLoadOptions collisionOptions;
            collisionOptions.flip      = true;
            collisionOptions.unitScale = 0.01f;

            auto terrain = API::Physics().LoadCollisionMesh(tmpStr1, collisionOptions);
            if (terrain)
            {
                auto rigidbody = AddComponent<Component::Rigidbody>();
                rigidbody->SetUseGravity(false);
                rigidbody->SetKinematic(true);
            }

            // DesertRendererのOnAwakeで参照するコンポーネントを先に追加する。
            AddComponent<Component::SandDustRenderer>();
            const auto desertRenderer = AddComponent<Component::DesertRenderer>();

            // メッシュとマテリアルをセット
            desertRenderer->SetShader(API::Shader().Load(Graphics::Assets::ShaderType::Vertex, "assets/shader/vs/VS_Standard.hlsl"));
            desertRenderer->SetShader(API::Shader().Load(Graphics::Assets::ShaderType::Pixel, "assets/shader/ps/PS_Desert.hlsl"));
            desertRenderer->SetMesh(std::move(mesh));
            desertRenderer->SetCastShadow(false);

            if (!terrain)
            {
                return;  // 読み込み/Cooking失敗
            }

            auto collider = AddComponent<Game::Component::MeshCollider>();
            // 頂点はゲーム単位に変換済みなので、配置倍率は1にする。
            const bool scaled = collider->SetScale({1.0f, 1.0f, 1.0f});
            collider->SetCenterOffset({0.0f, 0.0f, 0.0f});

            if (!scaled || !collider->SetMesh(terrain))
            {
                return;  // 初回設定に失敗した場合は当たり判定がない
            }
        }
    }  // namespace Object
}  // namespace Game
