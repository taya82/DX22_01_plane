//インクルード=================================================
#include "Texture.h"

#include <external/stb/stb_image.h>

#include "Engine/System/Debug/Logger.h"
#include "Engine/System/Render/Device.h"

namespace Graphics
{
    namespace Resources
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        Texture::Texture(PassKey) :
            m_bpp(0)
        {}

        /// <summary>
        /// ファイルからテクスチャをロードする
        /// </summary>
        /// <param name="fileName">ロードするテクスチャのファイル名</param>
        /// <returns>テクスチャの構築結果。失敗した場合はstd::nullopt</returns>
        std::optional<Graphics::Data::TextureBuildResult> Texture::Load(const std::string& fileName)
        {
            System::Debug::Logger::Log("Loading texture: " + fileName);

            Graphics::Data::TextureBuildResult buildResult;

            // stb_imageでロード
            unsigned char* pPixels = stbi_load(fileName.c_str(), &buildResult.width, &buildResult.height, &m_bpp, STBI_rgb_alpha);
            if (pPixels == nullptr)
            {
                System::Debug::Logger::ErrorToMessageBox("LoadTexture Error");
                return std::nullopt;
            }

            const bool result = CreateTextureResource(pPixels, buildResult.width, buildResult.height);
            stbi_image_free(pPixels);
            if (result == false)
            {
                System::Debug::Logger::ErrorToMessageBox("CreateTextureResource Error");
                return std::nullopt;
            }

            buildResult.pSRV = m_pSRV.Get();

            System::Debug::Logger::Log("Texture loaded successfully: " + fileName);
            return buildResult;
        }

        /// <summary>
        /// メモリからテクスチャをロードする
        /// </summary>
        /// <param name="pData">ロードするテクスチャのデータへのポインタ</param>
        /// <param name="len">データの長さ</param>
        /// <returns>テクスチャの構築結果。失敗した場合はstd::nullopt</returns>
        std::optional<Graphics::Data::TextureBuildResult> Texture::LoadFromMemory(my::observer_ptr<const unsigned char> pData,
                                                                                  int len)
        {
            Graphics::Data::TextureBuildResult buildResult;

            // stb_imageでメモリからロード
            unsigned char* pPixels = stbi_load_from_memory(pData.get(), len, &buildResult.width, &buildResult.height, &m_bpp, STBI_rgb_alpha);
            if (pPixels == nullptr)
            {
                System::Debug::Logger::ErrorToMessageBox("LoadTextureFromMemory Error");
                return std::nullopt;
            }

            const bool result = CreateTextureResource(pPixels, buildResult.width, buildResult.height);
            stbi_image_free(pPixels);
            if (result == false)
            {
                System::Debug::Logger::ErrorToMessageBox("CreateTextureResource Error");
                return std::nullopt;
            }

            buildResult.pSRV = m_pSRV.Get();

            System::Debug::Logger::Log("Texture loaded successfully: FromMemory");
            return buildResult;
        }

        /// <summary>
        /// 非圧縮のBGRA8データからテクスチャをロードする
        /// </summary>
        /// <param name="pixels">BGRA8形式のピクセルデータ</param>
        /// <param name="width">画像の幅</param>
        /// <param name="height">画像の高さ</param>
        /// <returns>テクスチャの構築結果。失敗した場合はstd::nullopt</returns>
        std::optional<Graphics::Data::TextureBuildResult> Texture::LoadFromBGRA(std::span<const unsigned char> pixels,
                                                                                unsigned int width,
                                                                                unsigned int height)
        {
            if (width == 0 || height == 0 || width > D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION || height > D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION
                || pixels.size() != width * height * 4)
            {
                return std::nullopt;
            }

            Graphics::Data::TextureBuildResult buildResult {};
            buildResult.width  = static_cast<int>(width);
            buildResult.height = static_cast<int>(height);
            m_bpp              = 4;

            const bool result = CreateTextureResource(pixels.data(), buildResult.width, buildResult.height, DXGI_FORMAT_B8G8R8A8_UNORM);
            if (result == false)
            {
                return std::nullopt;
            }

            buildResult.pSRV = m_pSRV.Get();
            return buildResult;
        }

        /// <summary>
        /// GPUにテクスチャをセットする
        /// </summary>
        void Texture::Bind(unsigned int slot) const
        {
            my::observer_ptr<ID3D11DeviceContext> pContext = System::Render::GetDeviceContext();
            if (!pContext)
            {
                System::Debug::Logger::ErrorToMessageBox("Texture::Bind: Failed to get device context.");
                return;
            }

            pContext->PSSetShaderResources(slot, 1, m_pSRV.GetAddressOf());
        }

        /// <summary>
        /// テクスチャリソースとシェーダーリソースビューを作成する
        /// </summary>
        /// <param name="pPixels">ピクセルデータの先頭ポインタ</param>
        /// <param name="width">画像の幅</param>
        /// <param name="height">画像の高さ</param>
        /// <param name="format">ピクセルデータのフォーマット</param>
        /// <returns>作成に成功した場合はtrue</returns>
        bool Texture::CreateTextureResource(my::observer_ptr<const unsigned char> pPixels, int width, int height, DXGI_FORMAT format)
        {
            if (!pPixels)
            {
                return false;
            }

            my::observer_ptr<ID3D11Device> pDevice = System::Render::GetDevice();
            if (!pDevice)
            {
                return false;
            }

            // テクスチャ設定
            D3D11_TEXTURE2D_DESC desc {};
            desc.Width            = static_cast<UINT>(width);
            desc.Height           = static_cast<UINT>(height);
            desc.MipLevels        = 1;
            desc.ArraySize        = 1;
            desc.Format           = format;
            desc.SampleDesc.Count = 1;
            desc.Usage            = D3D11_USAGE_DEFAULT;
            desc.BindFlags        = D3D11_BIND_SHADER_RESOURCE;
            desc.CPUAccessFlags   = 0;

            D3D11_SUBRESOURCE_DATA subResource {};
            subResource.pSysMem          = pPixels.get();
            subResource.SysMemPitch      = width * 4;  // RGBA8 / BGRA8
            subResource.SysMemSlicePitch = 0;

            HRESULT hr = pDevice->CreateTexture2D(&desc, &subResource, m_pTexture2D.ReleaseAndGetAddressOf());
            if (FAILED(hr))
            {
                return false;
            }

            // SRV生成
            hr = pDevice->CreateShaderResourceView(m_pTexture2D.Get(), nullptr, m_pSRV.ReleaseAndGetAddressOf());
            if (FAILED(hr))
            {
                return false;
            }

            return true;
        }
    }  // namespace Resources
}  // namespace Graphics