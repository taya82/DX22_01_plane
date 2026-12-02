//インクルード=================================================
#include "Material.h"

#include "Engine/Graphics/Resources/BufferWriter.h"

// API
#include "Engine/API/TextureManagerAPI.h"

namespace Graphics
{
    namespace Assets
    {
        /// <summary>
        /// マテリアルの生成
        /// </summary>
        /// <param name="mtrl">マテリアルのデータ</param>
        /// <returns>初期化に成功したかどうか</returns>
        bool Material::Create(const Data& mtrl)
        {
            return Create(mtrl, {});
        }

        /// <summary>
        /// マテリアルの生成
        /// </summary>
        /// <param name="mtrl">マテリアルのデータ</param>
        /// <param name="texture">マテリアルに使うテクスチャ</param>
        /// <returns>初期化に成功したかどうか</returns>
        bool Material::Create(const Data& mtrl, TextureData texture)
        {
            // マテリアルデータをセット
            m_data = mtrl;

            // セットしたマテリアルデータがテクスチャの描画を有効にしている場合はテクスチャをセット
            if (texture.pTexture && IsTextureEnable())
            {
                m_texture.pTexture    = std::move(texture.pTexture);
                m_texture.textureName = std::move(texture.textureName);
            }

            return true;
        }

        /// <summary>
        /// マテリアル、シェーダー、テクスチャをGPUにセットする
        /// </summary>
        void Material::Bind() const
        {
            // マテリアルのデータを定数バッファに書き込む
            Resources::BufferWriter::WriteBuffer("MaterialBuffer", m_data);

            // テクスチャをGPUにセット
            if (m_data.textureEnable == TRUE && m_texture.pTexture)
            {
                API::Texture().Bind(m_texture.pTexture);
            }
        }
    }  // namespace Assets
}  // namespace Graphics