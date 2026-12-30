#pragma once

#include <d3d11.h>

#include <filesystem>
#include <my/observer_ptr.h>
#include <optional>
#include <span>
#include <string>
#include <wrl/client.h>

#include "Engine/Common/Noncopyable.h"
#include "Engine/Graphics/Data/TextureBuildResult.h"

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
            [[nodiscard]] std::optional<Graphics::Data::TextureBuildResult> Load(const std::string& fileName);

            // メモリからロード
            [[nodiscard]] std::optional<Graphics::Data::TextureBuildResult> LoadFromMemory(my::observer_ptr<const unsigned char> pData,
                                                                                           int len);

            // 展開済みの内蔵テクスチャをロード
            [[nodiscard]] std::optional<Graphics::Data::TextureBuildResult> LoadFromBGRA(std::span<const unsigned char> pixels,
                                                                                         unsigned int width,
                                                                                         unsigned int height);

            // GPUにセット
            void Bind(unsigned int slot = 0) const;

        private:
            ComPtr<ID3D11ShaderResourceView> m_pSRV;
            ComPtr<ID3D11Texture2D> m_pTexture2D;

            int m_bpp;

        private:
            // 共通リソース作成
            bool CreateTextureResource(my::observer_ptr<const unsigned char> pPixels,
                                       int width,
                                       int height,
                                       DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM);
        };
    }  // namespace Resources
}  // namespace Graphics