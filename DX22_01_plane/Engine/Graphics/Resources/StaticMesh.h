#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "Engine/Graphics/Data/MeshBuildResult.h"
#include "Engine/Graphics/Data/StandardVertex.h"
#include "Mesh.h"

namespace Graphics
{
    namespace Assets
    {
        class Texture;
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
            using TextureContainer = std::vector<std::shared_ptr<const Assets::Texture>>;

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

            [[nodiscard]] std::optional<Graphics::Data::MeshBuildResult> Load(const std::string& filename,
                                                                              const std::string& textureDirectory,
                                                                              bool flip,
                                                                              unsigned int gridDivisions);
        };
    }  // namespace Resources
}  // namespace Graphics
