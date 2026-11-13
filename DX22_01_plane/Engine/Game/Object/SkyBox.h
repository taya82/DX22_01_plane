#pragma once

#include <SimpleMath.h>
#include <memory>
#include <string>
#include <my/observer_ptr.h>

#include "GameObject.h"
#include "engine/common/TypeInfoMacro.h"

namespace Graphics
{
    namespace Assets
    {
        class Material;
    }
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

            // 2:1の正距円筒図法の全天球画像。空文字でグラデーションに戻す。
            // 読み込み失敗時は現在の画像を維持する。
            [[nodiscard]] bool SetPanoramaTexture(const std::string& filePath);

        protected:
            void OnAwake() override;
            void OnDestroy() override;

        private:
            my::observer_ptr<Component::MeshRenderer> m_pMeshRenderer;
            std::shared_ptr<Graphics::Assets::Material> m_material;
        };
    }  // namespace Object
}  // namespace Game
