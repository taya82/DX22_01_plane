#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "Mesh.h"
#include "Engine/Graphics/Data/StandardVertex.h"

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
        class TextureAsset;
        class MeshManager;
    }  // namespace Assets

    namespace Resources
    {
        /// <summary>
        /// 静的メッシュを表すクラス
        /// </summary>
        class StaticMesh : public Mesh<Data::StandardVertex>
        {
        public:
            using TextureContainer = std::vector<std::shared_ptr<const Assets::TextureAsset>>;

        public:
            /// <summary>
            /// MeshManager だけがこのクラスのインスタンスを生成・破棄できるようにするための鍵クラス
            /// </summary>
            class PassKey
            {
                friend class Graphics::Assets::MeshManager;

            private:
                explicit PassKey() = default;
            };

        public:
            // 鍵を持っている人だけが、このオブジェクトを生成できる
            explicit StaticMesh(PassKey) {}

            [[nodiscard]] bool Load(const std::string& filename,
                                    const std::string& textureDirectory,
                                    bool flip,
                                    std::vector<Graphics::Data::ModelNode>& outNodes,
                                    std::size_t& outRootNodeIndex,
                                    std::vector<Graphics::Data::Subset>& outSubsets,
                                    std::vector<std::shared_ptr<const Assets::Material>>& outMaterials,
                                    Game::Math::Bounds& outBounds);
        };
    }  // namespace Resources
}  // namespace Graphics
