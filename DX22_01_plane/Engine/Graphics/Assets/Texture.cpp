//インクルード=================================================
#include "Texture.h"

#include <utility>

#include "TextureManager.h"

namespace Graphics
{
    namespace Assets
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="data">テクスチャアセットの初期化データ</param>
        /// <param name="manager">テクスチャマネージャーの参照</param>
        Texture::Texture(PassKey, Data data, TextureManager& manager) :
            m_data(std::move(data)),
            m_manager(manager)
        {}

        /// <summary>
        /// テクスチャマネージャーにテクスチャの破棄を依頼する
        /// </summary>
        Texture::~Texture()
        {
            m_manager.Release(m_data.id, m_data.name);
        }
    }  // namespace Assets
}  // namespace Graphics