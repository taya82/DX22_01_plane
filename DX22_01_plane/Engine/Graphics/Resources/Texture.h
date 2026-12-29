#pragma once

#include <d3d11.h>

#include <filesystem>
#include <my/observer_ptr.h>
#include <string>
#include <wrl/client.h>

#include "Engine/Common/Noncopyable.h"

using Microsoft::WRL::ComPtr;

namespace Graphics
{
    namespace Assets
    {
        class TextureManager;
    }

    namespace Resources
    {
        /// <summary>
        /// テクスチャを表現するクラス
        /// </summary>
        class Texture : private Common::NonCopyable
        {
        public:
            /// <summary>
            /// TextureManager だけがこのクラスのインスタンスを生成できるようにするための鍵クラス
            /// </summary>
            class PassKey
            {
                friend class Graphics::Assets::TextureManager;

            private:
                explicit PassKey() = default;
            };

        public:
            // 鍵を持っている人だけが、このオブジェクトを生成できる
            explicit Texture(PassKey);

            // ファイルからロード
            [[nodiscard]] bool Load(const std::string& fileName, int& widthOut, int& heightOut);
            // メモリからロード
            [[nodiscard]] bool LoadFromMemory(my::observer_ptr<const unsigned char> pData, int len, int& widthOut, int& heightOut);

            // GPUにセット
            void Bind(unsigned int slot = 0) const;

        public:
            // --- ゲッター ---

            [[nodiscard]] my::observer_ptr<ID3D11ShaderResourceView> GetShaderResourceView(PassKey) const
            {
                return m_pSRV.Get();
            }

        private:
            ComPtr<ID3D11ShaderResourceView> m_pSRV;
            ComPtr<ID3D11Texture2D> m_pTexture2D;

            int m_bpp;

        private:
            // 共通リソース作成
            bool CreateTextureResource(my::observer_ptr<const unsigned char> pPixels, int width, int height);
        };
    }  // namespace Resources
}  // namespace Graphics