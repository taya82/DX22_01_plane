#pragma once

#include <Windows.h>

#include <SimpleMath.h>
#include <memory>
#include <string>
#include <wrl/client.h>

#include "Engine/Common/Noncopyable.h"

using Microsoft::WRL::ComPtr;

namespace Graphics
{
    namespace Assets
    {
        class TextureAsset;

        /// <summary>
        /// <para>マテリアルを表現するクラス</para>
        /// <para>マテリアルのデータとテクスチャを持ちGPUにセットする機能を持つ</para>
        /// <para>マテリアルの変更があった場合にGPUに送るための更新処理も行う</para>
        /// </summary>
        class Material : private Common::NonCopyable
        {
        public:
            /// <summary>
            /// <para>マテリアルの各種パラメータを保持する構造体</para>
            /// </summary>
            struct Data
            {
                DirectX::SimpleMath::Color ambient;   // 環境反射
                DirectX::SimpleMath::Color diffuse;   // 拡散反射
                DirectX::SimpleMath::Color specular;  // 鏡面反射
                DirectX::SimpleMath::Color emission;  // 発光
                float shininess    = 0.0f;            // 光沢の滑らかさ
                BOOL textureEnable = FALSE;           // テクスチャを使うか否かのフラグ
                BOOL dummy[2];
            };

            /// <summary>
            /// マテリアルが使っているテクスチャのデータを保持する構造体
            /// </summary>
            struct TextureData
            {
                std::shared_ptr<const TextureAsset> pTexture;  // テクスチャ
                std::string textureName;                       // テクスチャの名前
            };

        public:
            [[nodiscard]] bool Create(const Data& mtrl);
            [[nodiscard]] bool Create(const Data& mtrl, TextureData texture);

            void Bind() const;

            /// <summary>
            /// テクスチャが有効かどうかを取得する
            /// </summary>
            /// <returns>テクスチャが有効であれば true を返す</returns>
            [[nodiscard]] bool IsTextureEnable() const
            {
                return m_data.textureEnable == TRUE;
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] const std::string& GetTextureName() const
            {
                return m_texture.textureName;
            }

            // --- セッター ---

            void SetMaterial(const Data& mtrl)
            {
                m_data = mtrl;
            }

            void SetDiffuse(DirectX::XMFLOAT4 diffuse)
            {
                m_data.diffuse = diffuse;
            }

            void SetAmbient(DirectX::XMFLOAT4 ambient)
            {
                m_data.ambient = ambient;
            }

            void SetSpecular(DirectX::XMFLOAT4 specular)
            {
                m_data.specular = specular;
            }

            void SetEmission(DirectX::XMFLOAT4 emission)
            {
                m_data.emission = emission;
            }

            void SetShininess(float shininess)
            {
                m_data.shininess = shininess;
            }

            void SetTexture(std::shared_ptr<const TextureAsset> texture)
            {
                m_data.textureEnable = (texture != nullptr) ? TRUE : FALSE;
                m_texture.pTexture   = std::move(texture);
            }

            void SetTextureName(const std::string& textureName)
            {
                m_texture.textureName = textureName;
            }

        private:
            Data m_data;
            TextureData m_texture;
        };
    }  // namespace Assets
}  // namespace Graphics