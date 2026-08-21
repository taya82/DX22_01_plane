//インクルード=================================================
#include "Box.h"

#include <utility>

#include "engine/ShaderType.h"
#include "engine/game/component/BoxCollider.h"
#include "engine/game/component/MeshRenderer.h"
#include "engine/game/component/Rigidbody.h"
#include "engine/game/component/Transform.h"

// API
#include "engine/api/MeshManagerAPI.h"
#include "engine/api/ShaderManagerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// レイヤーを設定する
        /// </summary>
        /// <param name="layer">設定先のレイヤー</param>
        Box::Box(Core::Layer layer) :
            GameObject(layer),
            m_position(DSMath::Vector3::Zero)
        {}

        Box::~Box() = default;

        /// <summary>
        /// ボックスの描画に必要なコンポーネントを初期化する
        /// </summary>
        void Box::Initialize()
        {
            GameObject::Initialize();

            m_pTransform->SetPosition(m_position);
            m_pMeshRenderer = AddComponent<Component::MeshRenderer>();

            // セッターで指定した位置を維持する、移動可能なコライダーとして設定する。
            m_pRigidbody = AddComponent<Component::Rigidbody>();
            m_pRigidbody->SetUseGravity(false);
            m_pRigidbody->SetKinematic(true);

            auto collider = AddComponent<Component::BoxCollider>();
            collider->SetSize(DSMath::Vector3::One);

            std::shared_ptr<const Graphics::Assets::MeshAsset> mesh =
                API::Mesh().CreateBoxMesh();
            if (!mesh)
            {
                return;
            }

            m_pMeshRenderer->SetShader(
                API::Shader().Load(Graphics::Assets::ShaderType::Vertex,
                                   "assets/shader/vs/VS_Standard.hlsl"));
            m_pMeshRenderer->SetShader(
                API::Shader().Load(Graphics::Assets::ShaderType::Pixel,
                                   "assets/shader/ps/PS_PhongShading.hlsl"));
            m_pMeshRenderer->SetMesh(std::move(mesh));
        }

        /// <summary>
        /// 更新処理
        /// </summary>
        void Box::Update()
        {
            GameObject::Update();
        }

        /// <summary>
        /// 終了処理
        /// </summary>
        void Box::Finalize()
        {
            m_pMeshRenderer.reset();
            m_pRigidbody.reset();
            GameObject::Finalize();
        }

        /// <summary>
        /// 位置を設定する
        /// </summary>
        /// <param name="position">設定する位置</param>
        void Box::SetPosition(const DSMath::Vector3& position)
        {
            m_position = position;

            if (m_pTransform)
            {
                m_pTransform->SetPosition(position);
            }

            // Colliderが参照するPhysXアクターの位置も同時に更新する。
            if (m_pRigidbody)
            {
                m_pRigidbody->SetPosition(position);
            }
        }

        /// <summary>
        /// 位置を設定する
        /// </summary>
        /// <param name="x">X座標</param>
        /// <param name="y">Y座標</param>
        /// <param name="z">Z座標</param>
        void Box::SetPosition(float x, float y, float z)
        {
            SetPosition({x, y, z});
        }
    }  // namespace Object
}  // namespace Game
