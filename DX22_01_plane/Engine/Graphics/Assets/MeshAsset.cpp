//インクルード=================================================
#include "MeshAsset.h"

#include <utility>

#include "MeshManager.h"

namespace Graphics
{
    namespace Assets
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="id">メッシュのID</param>
        /// <param name="name">メッシュの名前</param>
        /// <param name="nodes">モデル内のノード階層</param>
        /// <param name="rootNodeIndex">ルートノードのインデックス</param>
        /// <param name="subsets">メッシュのサブセット</param>
        /// <param name="materials">メッシュのマテリアル</param>
        /// <param name="bounds">計算されたバウンズ</param>
        /// <param name="manager">メッシュマネージャーへの参照</param>
        MeshAsset::MeshAsset(PassKey,
                             Graphics::Resources::MeshID id,
                             std::string name,
                             std::vector<Graphics::Data::ModelNode> nodes,
                             std::size_t rootNodeIndex,
                             std::vector<Graphics::Data::Subset> subsets,
                             std::vector<std::shared_ptr<const Assets::Material>> materials,
                             Game::Math::Bounds bounds,
                             MeshManager& manager) :
            m_meshID(id),
            m_name(std::move(name)),
            m_nodes(std::move(nodes)),
            m_rootNodeIndex(rootNodeIndex),
            m_subsets(std::move(subsets)),
            m_materials(std::move(materials)),
            m_bounds(std::move(bounds)),
            m_manager(manager)
        {}

        /// <summary>
        /// メッシュマネージャーにメッシュの破棄を依頼する
        /// </summary>
        MeshAsset::~MeshAsset()
        {
            m_manager.Release(m_meshID, m_name);
        }
    }  // namespace Assets
}  // namespace Graphics
