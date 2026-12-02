#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "Engine/Graphics/Resources/MeshID.h"
#include "Engine/Graphics/Data/ModelNode.h"
#include "Engine/Graphics/Data/Subset.h"
#include "Engine/Game/Math/Bounds.h"

namespace Graphics
{
    namespace Assets
    {
        class MeshManager;
        class Material;

        /// <summary>
        /// メッシュの情報を持つクラス
        /// </summary>
        class MeshAsset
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

        public:
            MeshAsset(PassKey,
                      Graphics::Resources::MeshID id,
                      std::string name,
                      std::vector<Graphics::Data::ModelNode> nodes,
                      std::size_t rootNodeIndex,
                      std::vector<Graphics::Data::Subset> subsets,
                      std::vector<std::shared_ptr<const Assets::Material>> materials,
                      Game::Math::Bounds bounds,
                      MeshManager& manager);
            ~MeshAsset();

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetId() const -> Graphics::Resources::MeshID
            {
                return m_meshID;
            }

            [[nodiscard]] auto GetName() const -> const std::string&
            {
                return m_name;
            }

            [[nodiscard]] auto GetNodes() const -> const std::vector<Graphics::Data::ModelNode>&
            {
                return m_nodes;
            }

            [[nodiscard]] std::size_t GetRootNodeIndex() const
            {
                return m_rootNodeIndex;
            }

            [[nodiscard]] auto GetSubsets() const -> const std::vector<Graphics::Data::Subset>&
            {
                return m_subsets;
            }

            [[nodiscard]] auto GetMaterials() const -> const std::vector<std::shared_ptr<const Assets::Material>>&
            {
                return m_materials;
            }

            [[nodiscard]] auto GetBounds() const -> const Game::Math::Bounds&
            {
                return m_bounds;
            }

        private:
            Graphics::Resources::MeshID m_meshID;
            std::string m_name;

            std::vector<Graphics::Data::ModelNode> m_nodes;
            std::size_t m_rootNodeIndex = Graphics::Data::INVALID_NODE_INDEX;
            std::vector<Graphics::Data::Subset> m_subsets;
            std::vector<std::shared_ptr<const Assets::Material>> m_materials;
            Game::Math::Bounds m_bounds;  // バウンディングボックス（ローカル）

            MeshManager& m_manager;
        };
    }  // namespace Assets
}  // namespace Graphics
