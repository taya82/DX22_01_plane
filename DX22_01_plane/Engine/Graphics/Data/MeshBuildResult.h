#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include "Engine/Common/Math/Bounds.h"
#include "ModelNode.h"
#include "Subset.h"

namespace Graphics
{
    namespace Assets
    {
        class Material;
    }  // namespace Assets

    namespace Data
    {
        /// <summary>
        /// メッシュの構築結果
        /// </summary>
        struct MeshBuildResult
        {
            std::vector<ModelNode> nodes;
            std::size_t rootNodeIndex = INVALID_NODE_INDEX;
            std::vector<Subset> subsets;
            std::vector<std::shared_ptr<const Assets::Material>> materials;
            Common::Math::Bounds bounds;  // バウンディングボックス（ローカル）
        };
    }  // namespace Data
}  // namespace Graphics
