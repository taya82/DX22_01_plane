//インクルード=================================================
#include "TextureAsset.h"

#include "TextureManager.h"

namespace Graphics
{
    namespace Assets
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="id">テクスチャのID</param>
        /// <param name="name">テクスチャの名前</param>
        /// <param name="width">テクスチャの横幅</param>
        /// <param name="height">テクスチャの縦幅</param>
        /// <param name="srv">テクスチャが所有するシェーダーリソースビュー</param>
        /// <param name="manager">テクスチャマネージャーの参照</param>
        TextureAsset::TextureAsset(PassKey,
                                   Graphics::Resources::TextureID id,
                                   const std::string& name,
                                   int width,
                                   int height,
                                   my::observer_ptr<ID3D11ShaderResourceView> srv,
                                   TextureManager& manager) :
            m_textureID(id),
            m_name(name),
            m_width(width),
            m_height(height),
            m_pSRV(srv),
            m_manager(manager)
        {}

        /// <summary>
        /// テクスチャマネージャーにテクスチャの破棄を依頼する
        /// </summary>
        TextureAsset::~TextureAsset()
        {
            m_manager.Release(m_textureID, m_name);
        }
    }  // namespace Assets
}  // namespace Graphics