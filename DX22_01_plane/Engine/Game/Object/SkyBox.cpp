//インクルード=================================================
#include "SkyBox.h"

#include <utility>

#include "Engine/Graphics/Assets/Material.h"
#include "Engine/Graphics/Assets/TextureAsset.h"
#include "engine/game/component/MeshRenderer.h"
#include "engine/system/debug/Logger.h"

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

            auto material = std::make_shared<Graphics::Assets::Material>();
            Graphics::Assets::Material::Data data {};
            data.diffuse = DSMath::Color(1.0f, 1.0f, 1.0f, 1.0f);
            if (!material->Create(data))
            {
                return;
            }
            m_material = std::move(material);

            m_pMeshRenderer->SetMaterials({m_material});
            m_pMeshRenderer->SetCastShadow(false);
            m_pMeshRenderer->SetReceiveShadow(false);
            m_pMeshRenderer->SetFrustumCullingEnabled(false);
            System::Render::RenderStateSettings settings;
            settings.depthReadOnly = true;
            settings.doubleSided   = true;
            m_pMeshRenderer->SetRenderSettings(settings);
        }

        /// <summary>
        /// 天球画像を設定する。nullptr なら画像を解除する。
        /// </summary>
        /// <param name="texture">設定する天球画像</param>
        void SkyBox::SetPanoramaTexture(std::shared_ptr<const Graphics::Assets::TextureAsset> texture)
        {
            if (!m_material)
            {
                System::Debug::Logger::Warn("SkyBox::SetPanoramaTexture: Material is not initialized.");
                return;
            }
            m_material->SetTextureName(texture ? texture->GetName() : "");
            m_material->SetTexture(std::move(texture));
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
