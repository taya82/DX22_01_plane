#pragma once

#include <SimpleMath.h>
#include <memory>
#include <my/observer_ptr.h>

#include "GameObject.h"
#include "engine/common/TypeInfoMacro.h"

namespace Graphics
{
    namespace Assets
    {
        class Material;
        class TextureAsset;
    }  // namespace Assets
}  // namespace Graphics

namespace Game
{
    namespace Component
    {
        class MeshRenderer;
    }

    namespace Object
    {
        /// <summary>
        /// スカイボックスを描画するゲームオブジェクト
        /// </summary>
        class SkyBox : public GameObject
        {
            TYPE_INFO(SkyBox, &GameObject::s_typeInfo);

        public:
            explicit SkyBox(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);

        public:
            // --- セッター ---

            void SetPanoramaTexture(std::shared_ptr<const Graphics::Assets::TextureAsset> texture);

        protected:
            void OnAwake() override;
            void OnDestroy() override;

        private:
            my::observer_ptr<Component::MeshRenderer> m_pMeshRenderer;
            std::shared_ptr<Graphics::Assets::Material> m_material;
        };
    }  // namespace Object
}  // namespace Game
