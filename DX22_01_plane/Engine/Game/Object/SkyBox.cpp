//インクルード=================================================
#include "SkyBox.h"

#include <utility>

#include "engine/ShaderType.h"
#include "engine/Material.h"
#include "engine/game/component/MeshRenderer.h"

// API
#include "engine/api/MeshManagerAPI.h"
#include "engine/api/ShaderManagerAPI.h"
#include "engine/api/TextureManagerAPI.h"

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
        SkyBox::SkyBox(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            GameObject(layer, scene)
        {}

        /// <summary>
        /// スカイボックスの描画に必要なコンポーネントを初期化する
        /// </summary>
        void SkyBox::OnAwake()
        {
            GameObject::OnAwake();

            m_pMeshRenderer = AddComponent<Component::MeshRenderer>();

            std::shared_ptr<const Graphics::Assets::MeshAsset> mesh = API::Mesh().CreateBoxMesh();
            if (!mesh)
            {
                return;
            }

            auto vs = API::Shader().Load(Graphics::Assets::ShaderType::Vertex, "assets/shader/vs/VS_SkyBox.hlsl");
            auto ps = API::Shader().Load(Graphics::Assets::ShaderType::Pixel, "assets/shader/ps/PS_SkyBox.hlsl");
            if (!vs || !ps)
            {
                return;
            }

            auto material = std::make_shared<Graphics::Assets::Material>();
            Graphics::Assets::Material::Data data {};
            data.diffuse = DSMath::Color(1.0f, 1.0f, 1.0f, 1.0f);
            if (!material->Create(data))
            {
                return;
            }
            m_material = std::move(material);

            m_pMeshRenderer->SetMesh(std::move(mesh));
            m_pMeshRenderer->SetMaterials({m_material});
            m_pMeshRenderer->SetShader(std::move(vs));
            m_pMeshRenderer->SetShader(std::move(ps));
            m_pMeshRenderer->SetCastShadow(false);
            m_pMeshRenderer->SetReceiveShadow(false);
            m_pMeshRenderer->SetFrustumCullingEnabled(false);
            System::Render::RenderStateSettings settings;
            settings.depthReadOnly = true;
            settings.doubleSided = true;
            m_pMeshRenderer->SetRenderSettings(settings);
        }

        /// <summary>
        /// 全天球画像を設定する。空文字なら画像を解除する。
        /// </summary>
        bool SkyBox::SetPanoramaTexture(const std::string& filePath)
        {
            if (!m_material)
            {
                return false;
            }
            if (filePath.empty())
            {
                m_material->SetTexture(nullptr);
                m_material->SetTextureName("");
                return true;
            }
            auto texture = API::Texture().Load(filePath);
            if (!texture)
            {
                return false;
            }
            m_material->SetTexture(std::move(texture));
            m_material->SetTextureName(filePath);
            return true;
        }

        /// <summary>
        /// 終了処理
        /// </summary>
        void SkyBox::OnDestroy()
        {
            Deactivation();
            m_pMeshRenderer.reset();
            m_material.reset();
            GameObject::OnDestroy();
        }
    }  // namespace Object
}  // namespace Game
