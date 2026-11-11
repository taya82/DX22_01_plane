//インクルード=================================================
#include "Box.h"

#include <utility>

#include "engine/Material.h"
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
        /// <param name="scene">所属しているシーン</param>
        Box::Box(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene,
                 const DSMath::Vector3& position, const DSMath::Vector3& size,
                 const DSMath::Vector3& rotation) :
            GameObject(layer, scene),
            m_position(position),
            m_size(size),
            m_rotation(rotation)
        {}

        Box::~Box() = default;

        /// <summary>
        /// ボックスの描画に必要なコンポーネントを初期化する
        /// </summary>
        void Box::OnAwake()
        {
            GameObject::OnAwake();

            m_pTransform->SetPosition(m_position);
            m_pTransform->SetScale(m_size);
            m_pTransform->SetRotation(m_rotation);
            m_pMeshRenderer = AddComponent<Component::MeshRenderer>();

            // セッターで指定した位置を維持する、移動可能なコライダーとして設定する。
            m_pRigidbody = AddComponent<Component::Rigidbody>();
            m_pRigidbody->SetUseGravity(false);
            m_pRigidbody->SetKinematic(true);

            m_pBoxCollider = AddComponent<Component::BoxCollider>();
            m_pBoxCollider->SetSize(m_size);

            std::shared_ptr<const Graphics::Assets::MeshAsset> mesh = API::Mesh().CreateBoxMesh();
            if (!mesh)
            {
                return;
            }

            m_pMeshRenderer->SetShader(
                API::Shader().Load(Graphics::Assets::ShaderType::Vertex, "assets/shader/vs/VS_Standard.hlsl"));
            m_pMeshRenderer->SetShader(
                API::Shader().Load(Graphics::Assets::ShaderType::Pixel, "assets/shader/ps/PS_PhongShading.hlsl"));
            m_pMeshRenderer->SetMesh(std::move(mesh));

            auto material = std::make_unique<Graphics::Assets::Material>();
            Graphics::Assets::Material::Data materialData {};
            materialData.diffuse = DSMath::Color(0.5f, 0.5f, 0.5f, 1.0f);
            if (const bool result = material->Create(materialData); result == false)
            {
                return;
            }
            m_pMeshRenderer->SetMaterials({std::move(material)});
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
        void Box::OnDestroy()
        {
            Deactivation();
            m_pBoxCollider.reset();
            m_pMeshRenderer.reset();
            m_pRigidbody.reset();
            GameObject::OnDestroy();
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
                m_pRigidbody->SetPose(position, m_pTransform->GetRotationQuaternion());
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

        /// <summary>
        /// 表示メッシュとコライダーのサイズを設定する
        /// </summary>
        /// <param name="size">設定するサイズ</param>
        void Box::SetSize(const DSMath::Vector3& size)
        {
            m_size = size;

            if (m_pTransform)
            {
                m_pTransform->SetScale(size);
            }

            if (m_pBoxCollider)
            {
                m_pBoxCollider->SetSize(size);
            }
        }

        /// <summary>
        /// 表示メッシュとコライダーのサイズを設定する
        /// </summary>
        /// <param name="x">X方向のサイズ</param>
        /// <param name="y">Y方向のサイズ</param>
        /// <param name="z">Z方向のサイズ</param>
        void Box::SetSize(float x, float y, float z)
        {
            SetSize({x, y, z});
        }

        /// <summary>
        /// 表示メッシュとコライダーの回転を設定する
        /// </summary>
        /// <param name="rotation">度数法のオイラー角</param>
        void Box::SetRotation(const DSMath::Vector3& rotation)
        {
            m_rotation = rotation;

            if (!m_pTransform)
            {
                return;
            }

            m_pTransform->SetRotation(rotation);

            if (m_pRigidbody)
            {
                m_pRigidbody->SetPose(m_pTransform->GetPosition(), m_pTransform->GetRotationQuaternion());
            }
        }

        /// <summary>
        /// 表示メッシュとコライダーの回転を設定する
        /// </summary>
        /// <param name="x">X軸回転</param>
        /// <param name="y">Y軸回転</param>
        /// <param name="z">Z軸回転</param>
        void Box::SetRotation(float x, float y, float z)
        {
            SetRotation({x, y, z});
        }
    }  // namespace Object
}  // namespace Game
