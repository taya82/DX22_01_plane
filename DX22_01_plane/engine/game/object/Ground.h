#pragma once

#include <SimpleMath.h>
#include <memory>
#include <my/observer_ptr.h>

#include "GameObject.h"
#include "engine/common/TypeInfoMacro.h"

namespace Graphics::Assets
{
    class MeshAsset;
}

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// 地形を描画するゲームオブジェクト
        /// </summary>
        class Ground : public GameObject
        {
            TYPE_INFO(Ground, &GameObject::s_typeInfo);

        public:
            Ground(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene,
                   std::shared_ptr<const Graphics::Assets::MeshAsset> mesh);

        protected:
            void OnAwake() override;

        private:
            std::shared_ptr<const Graphics::Assets::MeshAsset> m_initialMesh;
        };
    }  // namespace Object
}  // namespace Game
