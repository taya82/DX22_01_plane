//インクルード=================================================
#include "Texture.h"

#include <external/stb/stb_image.h>

#include "System/Debug/DebugLogger.h"
#include "system/render/RenderSystem.h"

namespace Render = System::Render;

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
        /// <param name="widthOut">出力用のテクスチャ横幅</param>
        /// <param name="heightOut">出力用のテクスチャ縦幅</param>
        /// <returns>ロードに成功したかどうか</returns>
        bool Texture::Load(const std::string& fileName, int& widthOut, int& heightOut)
        {
            System::Debug::DebugLogger::Log("Loading texture: " + fileName);

            // stb_imageでロード
            unsigned char* pPixels = stbi_load(fileName.c_str(), &widthOut, &heightOut, &m_bpp, STBI_rgb_alpha);
            if (pPixels == nullptr)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("LoadTexture Error");
                return false;
            }

            if (const bool result = CreateTextureResource(pPixels, widthOut, heightOut); result == false)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("CreateTextureResource Error");
                stbi_image_free(pPixels);
                return false;
            }

            stbi_image_free(pPixels);
            System::Debug::DebugLogger::Log("Texture loaded successfully: " + fileName);

            return true;
        }

        /// <summary>
        /// メモリからテクスチャをロードする
        /// </summary>
        /// <param name="pData">ロードするテクスチャのデータへのポインタ</param>
        /// <param name="len">データの長さ</param>
        /// <param name="widthOut">出力用のテクスチャ横幅</param>
        /// <param name="heightOut">出力用のテクスチャ縦幅</param>
        /// <returns>ロードに成功したかどうか</returns>
        bool Texture::LoadFromMemory(my::observer_ptr<const unsigned char> pData,
                                     int len,
                                     int& widthOut,
                                     int& heightOut)
        {
            // stb_imageでメモリからロード
            my::observer_ptr<unsigned char> pPixels =
                stbi_load_from_memory(pData.get(), len, &widthOut, &heightOut, &m_bpp, STBI_rgb_alpha);
            if (pPixels == nullptr)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("LoadTextureFromMemory Error");
                return false;
            }

            if (const bool result = CreateTextureResource(pPixels, widthOut, heightOut); result == false)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("CreateTextureResource Error");
                stbi_image_free(pPixels.get());
                return false;
            }

            stbi_image_free(pPixels.get());
            System::Debug::DebugLogger::Log("Texture loaded successfully: FromMemory");

            return true;
        }

        /// <summary>
        /// GPUにテクスチャをセットする
        /// </summary>
        void Texture::Bind(unsigned int slot) const
        {
            my::observer_ptr<ID3D11DeviceContext> pContext = Render::RenderSystem::GetDeviceContext();
            if (!pContext)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("Texture::Bind: Failed to get device context.");
                return;
            }

            pContext->PSSetShaderResources(slot, 1, m_pSRV.GetAddressOf());
        }

        /// <summary>
        /// リソース作成処理を行う内部関数
        /// </summary>
        bool Texture::CreateTextureResource(my::observer_ptr<const unsigned char> pPixels, int width, int height)
        {
            if (!pPixels)
            {
                return false;
            }

            my::observer_ptr<ID3D11Device> pDevice = Render::RenderSystem::GetDevice();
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
            desc.Format           = DXGI_FORMAT_R8G8B8A8_UNORM;
            desc.SampleDesc.Count = 1;
            desc.Usage            = D3D11_USAGE_DEFAULT;
            desc.BindFlags        = D3D11_BIND_SHADER_RESOURCE;
            desc.CPUAccessFlags   = 0;

            D3D11_SUBRESOURCE_DATA subResource {};
            subResource.pSysMem          = pPixels.get();
            subResource.SysMemPitch      = width * 4;  // RGBA = 4 bytes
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