//インクルード=================================================
#include "MeshContainer.h"

#include "IMesh.h"

namespace Graphics
{
    namespace Resources
    {
        /// <summary>
        /// 指定されたIDのメッシュを追加
        /// </summary>
        /// <param name="id">メッシュのID</param>
        /// <param name="mesh">追加するメッシュ</param>
        void MeshContainer::AddMesh(MeshID id, std::unique_ptr<IMesh> mesh)
        {
            if (mesh)
            {
                m_storage.emplace(id, std::move(mesh));
            }
        }

        /// <summary>
        /// 指定されたIDのメッシュを取得
        /// </summary>
        /// <param name="id">メッシュのID</param>
        /// <returns>
        /// <para>指定されたIDのテクスチャへのポインタ</para>
        /// <para>該当するテクスチャが無ければ nullptr を返す</para>
        /// </returns>
        my::observer_ptr<IMesh> MeshContainer::FindMesh(MeshID id) const
        {
            auto it = m_storage.find(id);
            if (it != m_storage.end())
            {
                return my::observer_ptr(it->second);
            }

            return nullptr;
        }

        /// <summary>
        /// 指定されたIDのメッシュを削除
        /// </summary>
        /// <param name="id">メッシュのID</param>
        void MeshContainer::RemoveMesh(MeshID id)
        {
            m_storage.erase(id);
        }
    }  // namespace Resources
}  // namespace Graphics