#pragma once

#include <optional>
#include <string>

#include "Engine/Graphics/Data/MeshBuildResult.h"
#include "Engine/Graphics/Data/StandardVertex.h"
#include "Mesh.h"

namespace Graphics
{
    namespace Assets
    {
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
                                                                              unsigned int gridDivisions);

        private:
            // バイナリメッシュの読み込み
            [[nodiscard]] std::optional<Graphics::Data::MeshBuildResult> LoadBinary(const std::string& filename, const std::string& textureDirectory);
        };
    }  // namespace Resources
}  // namespace Graphics
