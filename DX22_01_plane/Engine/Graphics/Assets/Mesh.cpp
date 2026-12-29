//インクルード=================================================
#include "Mesh.h"

#include <utility>

#include "MeshManager.h"

namespace Graphics
{
    namespace Assets
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="data">メッシュアセットの初期化データ</param>
        /// <param name="manager">メッシュマネージャーへの参照</param>
        Mesh::Mesh(PassKey, Data data, MeshManager& manager) :
            m_data(std::move(data)),
            m_manager(manager)
        {}

        /// <summary>
        /// メッシュマネージャーにメッシュの破棄を依頼する
        /// </summary>
        Mesh::~Mesh()
        {
            m_manager.Release(m_data.id, m_data.name);
        }
    }  // namespace Assets
}  // namespace Graphics
