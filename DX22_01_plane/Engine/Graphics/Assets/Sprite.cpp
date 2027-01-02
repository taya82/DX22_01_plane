//インクルード=================================================
#include "Sprite.h"

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Graphics/Data/UnlitTextureVertex.h"
#include "Material.h"

namespace Graphics
{
    namespace Assets
    {  /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        Sprite::Sprite() :
            m_splitX(1),
            m_splitY(1)
        {}

        /// <summary>
        /// デフォルトデストラクタ
        /// </summary>
        Sprite::~Sprite() = default;

        /// <summary>
        /// <para>スプライトの頂点データを定義してメッシュバッファとマテリアルを生成</para>
        /// </summary>
        void Sprite::Create()
        {
            const float hw = 1.0f * 0.5f;
            const float hh = 1.0f * 0.5f;

            std::vector<Data::UnlitTextureVertex> vertices = {
                {{-hw, hh, 0.0f}, {1, 1, 1, 1}, {0.0f, 0.0f}},
                {{hw, hh, 0.0f}, {1, 1, 1, 1}, {1.0f, 0.0f}},
                {{-hw, -hh, 0.0f}, {1, 1, 1, 1}, {0.0f, 1.0f}},
                {{hw, -hh, 0.0f}, {1, 1, 1, 1}, {1.0f, 1.0f}},
            };

            Resources::MeshBuffer::Description desc {};
            desc.pVertex     = vertices.data();
            desc.vertexSize  = sizeof(Data::UnlitTextureVertex);
            desc.vertexCount = static_cast<UINT>(vertices.size());
            desc.topology    = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;

            if (const bool result = m_meshBuffer.Create(desc); result == false)
            {
                return;
            }

            // マテリアルデータを作成
            Material::Data mtrl {};
            mtrl.diffuse       = Common::Math::Color(1, 1, 1, 1);
            mtrl.textureEnable = true;

            // マテリアルを生成して初期化
            m_pMaterial = std::make_shared<Material>();
            if (const bool result = m_pMaterial->Create(mtrl); result == false)
            {
                // マテリアルの生成に失敗したらリセットする
                m_pMaterial.reset();
                return;
            }
        }

        /// <summary>
        /// テクスチャのセット
        /// </summary>
        /// <param name="texture">セットするテクスチャアセット</param>
        void Sprite::SetTexture(std::shared_ptr<const Texture> texture)
        {
            // マテリアルにテクスチャをセット
            if (texture && m_pMaterial)
            {
                m_pMaterial->SetTexture(std::move(texture));
            }
        }

        /// <summary>
        /// スプライトの分割数を設定
        /// </summary>
        /// <param name="sx">テクスチャの横分割数</param>
        /// <param name="sy">テクスチャの縦分割数</param>
        void Sprite::DivideSprite(int sx, int sy)
        {
            m_splitX = sx;
            m_splitY = sy;
        }

    }  // namespace Assets
}  // namespace Graphics