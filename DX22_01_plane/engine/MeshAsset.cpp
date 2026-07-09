//インクルード=================================================
#include "MeshAsset.h"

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
        /// <param name="subsets">メッシュのサブセット</param>
        /// <param name="materials">メッシュのマテリアル</param>
        /// <param name="bounds">計算されたバウンズ</param>
        /// <param name="manager">メッシュマネージャーへの参照</param>
        MeshAsset::MeshAsset(PassKey,
                             Graphics::Resources::MeshID id,
                             const std::string& name,
                             const std::vector<Graphics::Data::Subset>& subsets,
                             const std::vector<std::shared_ptr<const Assets::Material>>& materials,
                             const Game::Math::Bounds& bounds,
                             MeshManager& manager) :
            m_meshID(id),
            m_name(name),
            m_subsets(subsets),
            m_materials(materials),
            m_bounds(bounds),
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