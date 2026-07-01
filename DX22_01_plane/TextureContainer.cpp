//インクルード=================================================
#include "TextureContainer.h"

#include "Texture.h"

namespace Graphics
{
    namespace Resources
    {
        /// <summary>
        /// 指定されたIDのテクスチャを追加
        /// </summary>
        /// <param name="id">テクスチャのID</param>
        /// <param name="texture">追加するテクスチャ</param>
        void TextureContainer::AddTexture(TextureID id, std::unique_ptr<Texture> texture)
        {
            if (texture)
            {
                m_storage.emplace(id, std::move(texture));
            }
        }

        /// <summary>
        /// 指定されたIDのテクスチャを取得
        /// </summary>
        /// <param name="id">テクスチャのID</param>
        /// <returns>
        /// <para>指定されたIDのテクスチャへのポインタ</para>
        /// <para>該当するテクスチャが無ければ nullptr を返す</para>
        /// </returns>
        my::observer_ptr<Texture> TextureContainer::FindTexture(TextureID id) const
        {
            auto it = m_storage.find(id);
            if (it != m_storage.end())
            {
                return my::observer_ptr(it->second);
            }

            return nullptr;
        }

        /// <summary>
        /// 指定されたIDのテクスチャを削除
        /// </summary>
        /// <param name="id">テクスチャのID</param>
        void TextureContainer::RemoveTexture(TextureID id)
        {
            m_storage.erase(id);
        }
    }  // namespace Resources
}  // namespace Graphics