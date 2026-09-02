//インクルード=================================================
#include "PixelShader.h"

#include "System/Debug/DebugLogger.h"
#include "system/render/RenderSystem.h"

namespace Render = System::Render;

namespace Graphics
{
    namespace Resources
    {
        /// <summary>
        /// ピクセルシェーダーの生成
        /// </summary>
        /// <param name="filePath">シェーダーファイルのパス</param>
        /// <param name="entryPoint">シェーダーのエントリーポイント関数名</param>
        /// <returns>生成に成功したかどうか</returns>
        bool PixelShader::Create(const std::string& filePath, const std::string& entryPoint)
        {
            if (const bool result = Compile(filePath, entryPoint, "ps_5_0"); result == false)
            {
                return false;
            }

            my::observer_ptr<ID3D11Device> pDevice = Render::RenderSystem::GetDevice();
            if (!pDevice)
            {
                return false;
            }

            HRESULT hr = pDevice->CreatePixelShader(m_pBlob->GetBufferPointer(),
                                                    m_pBlob->GetBufferSize(),
                                                    nullptr,
                                                    m_pPixelShader.ReleaseAndGetAddressOf());

            if (FAILED(hr))
            {
                System::Debug::DebugLogger::ErrorToMessageBox("CreatePixelShader Error");
                return false;
            }

            return true;
        }

        /// <summary>
        /// シェーダーをGPUに適用する
        /// </summary>
        void PixelShader::Bind() const
        {
            my::observer_ptr<ID3D11DeviceContext> pContext = Render::RenderSystem::GetDeviceContext();
            if (!pContext)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("PixelShader::Bind: Failed to get device context.");
                return;
            }

            pContext->PSSetShader(m_pPixelShader.Get(), nullptr, 0);

            for (UINT i = 0; i < m_buffers.size(); ++i)
            {
                pContext->PSSetConstantBuffers(m_bufferSlots[i], 1, m_buffers[i].GetAddressOf());
            }
        }

        /// <summary>
        /// シェーダーのバインドを解除する
        /// </summary>
        void PixelShader::Unbind()
        {
            my::observer_ptr<ID3D11DeviceContext> pContext = Render::RenderSystem::GetDeviceContext();
            if (!pContext)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("PixelShader::Unbind: Failed to get device context.");
                return;
            }

            pContext->PSSetShader(nullptr, nullptr, 0);
        }
    }  // namespace Resources
}  // namespace Graphics