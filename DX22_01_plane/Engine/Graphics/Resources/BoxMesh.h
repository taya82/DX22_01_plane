#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include "Engine/Graphics/Data/StandardVertex.h"
#include "Mesh.h"

namespace Game
{
    namespace Math
    {
        struct Bounds;
    }
}  // namespace Game

namespace Graphics
{
    namespace Data
    {
        struct ModelNode;
        struct Subset;
    }  // namespace Data

    namespace Assets
    {
        class Material;
        class MeshManager;
    }  // namespace Assets

    namespace Resources
    {
        /// <summary>
        /// 原点を中心とする一辺1のボックスメッシュを表すクラス
        /// </summary>
        class BoxMesh : public Mesh<Data::StandardVertex>
        {
        public:
            /// <summary>
            /// MeshManager だけがこのクラスのインスタンスを生成できるようにするための鍵クラス
            /// </summary>
            class PassKey
            {
                friend class Graphics::Assets::MeshManager;

            private:
                explicit PassKey() = default;
            };

        public:
            // 鍵を持っている人だけが、このオブジェクトを生成できる
            explicit BoxMesh(PassKey) {}

            [[nodiscard]] bool Create(std::vector<Graphics::Data::ModelNode>& outNodes,
                                      std::size_t& outRootNodeIndex,
                                      std::vector<Graphics::Data::Subset>& outSubsets,
                                      std::vector<std::shared_ptr<const Assets::Material>>& outMaterials,
                                      Game::Math::Bounds& outBounds);
        };
    }  // namespace Resources
}  // namespace Graphics
