#pragma once

#include <optional>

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

            [[nodiscard]] std::optional<Graphics::Data::MeshBuildResult> Create();
        };
    }  // namespace Resources
}  // namespace Graphics
