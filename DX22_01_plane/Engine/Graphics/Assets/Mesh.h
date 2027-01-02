#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "Engine/Common/Math/Bounds.h"
#include "Engine/Graphics/Data/ModelNode.h"
#include "Engine/Graphics/Data/Subset.h"
#include "Engine/Graphics/Resources/MeshID.h"

namespace Graphics
{
    namespace Assets
    {
        class MeshManager;
        class Material;

        /// <summary>
        /// メッシュの情報を持つクラス
        /// </summary>
        class Mesh
        {
        public:
            /// <summary>
            /// MeshManager だけがこのクラスのインスタンスを生成できるようにするための鍵クラス
            /// </summary>
            class PassKey
            {
                friend class MeshManager;

            private:
                explicit PassKey() = default;
            };

            /// <summary>
            /// メッシュアセットの初期化データ
            /// </summary>
            struct Data
            {
                Graphics::Resources::MeshID id = 0;
                std::string name;
                std::vector<Graphics::Data::ModelNode> nodes;
                std::size_t rootNodeIndex = Graphics::Data::INVALID_NODE_INDEX;
                std::vector<Graphics::Data::Subset> subsets;
                std::vector<std::shared_ptr<const Assets::Material>> materials;
                Common::Math::Bounds bounds;  // バウンディングボックス（ローカル）
            };

        public:
            Mesh(PassKey, Data data, MeshManager& manager);
            ~Mesh();

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetId() const -> Graphics::Resources::MeshID
            {
                return m_data.id;
            }

            [[nodiscard]] auto GetName() const -> const std::string&
            {
                return m_data.name;
            }

            [[nodiscard]] auto GetNodes() const -> const std::vector<Graphics::Data::ModelNode>&
            {
                return m_data.nodes;
            }

            [[nodiscard]] std::size_t GetRootNodeIndex() const
            {
                return m_data.rootNodeIndex;
            }

            [[nodiscard]] auto GetSubsets() const -> const std::vector<Graphics::Data::Subset>&
            {
                return m_data.subsets;
            }

            [[nodiscard]] auto GetMaterials() const -> const std::vector<std::shared_ptr<const Assets::Material>>&
            {
                return m_data.materials;
            }

            [[nodiscard]] auto GetBounds() const -> const Common::Math::Bounds&
            {
                return m_data.bounds;
            }

        private:
            Data m_data;
            MeshManager& m_manager;
        };
    }  // namespace Assets
}  // namespace Graphics
