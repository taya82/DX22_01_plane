#pragma once

#pragma once

#include <memory>
#include <my/observer_ptr.h>
#include <string>
#include <vector>

#include "MeshID.h"
#include "Subset.h"
#include "game/math/Bounds.h"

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

        private:
            Graphics::Resources::MeshID m_meshID;
            std::string m_name;
            std::vector<Graphics::Data::Subset> m_subsets;
            std::vector<std::shared_ptr<const Assets::Material>> m_materials;
            Game::Math::Bounds m_bounds;  // バウンディングボックス（ローカル）

            MeshManager& m_manager;

        public:
            MeshAsset(PassKey,
                      Graphics::Resources::MeshID id,
                      const std::string& name,
                      const std::vector<Graphics::Data::Subset>& subsets,
                      const std::vector<std::shared_ptr<const Assets::Material>>& materials,
                      const Game::Math::Bounds& bounds,
                      MeshManager& manager);
            ~MeshAsset();

        public:
            // --- ゲッター ---

            [[nodiscard]] auto id() const -> Graphics::Resources::MeshID
            {
                return m_meshID;
            }

            [[nodiscard]] auto name() const -> const std::string&
            {
                return m_name;
            }

            [[nodiscard]] auto subsets() const -> const std::vector<Graphics::Data::Subset>&
            {
                return m_subsets;
            }

            [[nodiscard]] auto materials() const -> const std::vector<std::shared_ptr<const Assets::Material>>&
            {
                return m_materials;
            }

            [[nodiscard]] auto bounds() const -> const Game::Math::Bounds&
            {
                return m_bounds;
            }
        };
    }  // namespace Assets
}  // namespace Graphics