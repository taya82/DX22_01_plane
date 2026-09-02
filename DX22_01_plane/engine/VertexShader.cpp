//インクルード=================================================
#include "VertexShader.h"
#include <d3dcompiler.h>

#include "System/Debug/DebugLogger.h"
#include "system/render/RenderSystem.h"

// 外部ライブラリ
#pragma comment(lib, "dxguid.lib")

namespace Render = System::Render;

namespace Graphics
{
    namespace Resources
    {
        namespace
        {
            [[nodiscard]] DXGI_FORMAT ResolveFormat(D3D_REGISTER_COMPONENT_TYPE componentType, BYTE mask);
        }

        /// <summary>
        /// 頂点シェーダーの生成
        /// </summary>
        /// <param name="filePath">シェーダーファイルのパス</param>
        /// <param name="entryPoint">シェーダーのエントリーポイント関数名</param>
        /// <returns>生成に成功したかどうか</returns>
        bool VertexShader::Create(const std::string& filePath, const std::string& entryPoint)
        {
            // コンパイル
            if (const bool result = Compile(filePath, entryPoint, "vs_5_0"); result == false)
            {
                return false;
            }

            my::observer_ptr<ID3D11Device> pDevice = Render::RenderSystem::GetDevice();
            if (!pDevice)
            {
                return false;
            }

            // 頂点シェーダー生成
            HRESULT hr = pDevice->CreateVertexShader(m_pBlob->GetBufferPointer(),
                                                     m_pBlob->GetBufferSize(),
                                                     nullptr,
                                                     m_pVertexShader.ReleaseAndGetAddressOf());

            if (FAILED(hr))
            {
                System::Debug::DebugLogger::ErrorToMessageBox("CreateVertexShader Error");
                return false;
            }

            // リフレクションでInputLayoutを自動生成
            if (const bool result = CreateInputLayoutFromReflection(); result == false)
            {
                return false;
            }

            return true;
        }

        /// <summary>
        /// シェーダーをGPUに適用する
        /// </summary>
        void VertexShader::Bind() const
        {
            my::observer_ptr<ID3D11DeviceContext> pContext = Render::RenderSystem::GetDeviceContext();
            if (!pContext)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("VertexShader::Bind: Failed to get device context.");
                return;
            }

            pContext->VSSetShader(m_pVertexShader.Get(), nullptr, 0);
            pContext->IASetInputLayout(m_pInputLayout.Get());

            for (UINT i = 0; i < m_buffers.size(); ++i)
            {
                pContext->VSSetConstantBuffers(m_bufferSlots[i], 1, m_buffers[i].GetAddressOf());
            }
        }

        /// <summary>
        /// シェーダーのバインドを解除する
        /// </summary>
        void VertexShader::Unbind()
        {
            my::observer_ptr<ID3D11DeviceContext> pContext = Render::RenderSystem::GetDeviceContext();
            if (!pContext)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("VertexShader::Unbind: Failed to get device context.");
                return;
            }

            pContext->VSSetShader(nullptr, nullptr, 0);
            pContext->IASetInputLayout(nullptr);
        }

        /// <summary>
        /// シェーダーリフレクションからInputLayoutを作成する内部関数
        /// </summary>
        /// <returns>生成に成功したかどうか</returns>
        bool VertexShader::CreateInputLayoutFromReflection()
        {
            my::observer_ptr<ID3D11Device> pDevice = Render::RenderSystem::GetDevice();
            if (!pDevice)
            {
                System::Debug::DebugLogger::ErrorToMessageBox(
                    "CreateInputLayoutFromReflection: Device is not available");
                return false;
            }

            // リフレクション取得
            ComPtr<ID3D11ShaderReflection> pReflection;
            HRESULT hr = D3DReflect(m_pBlob->GetBufferPointer(),
                                    m_pBlob->GetBufferSize(),
                                    IID_ID3D11ShaderReflection,
                                    reinterpret_cast<void**>(pReflection.GetAddressOf()));
            if (FAILED(hr))
            {
                System::Debug::DebugLogger::ErrorToMessageBox("D3DReflect Error");
                return false;
            }

            // シェーダー全体の情報を取得
            D3D11_SHADER_DESC shaderDesc {};
            pReflection->GetDesc(&shaderDesc);

            // 入力パラメータからInputElementDescを構築
            std::vector<D3D11_INPUT_ELEMENT_DESC> inputElements;

            for (UINT i = 0; i < shaderDesc.InputParameters; ++i)
            {
                D3D11_SIGNATURE_PARAMETER_DESC paramDesc {};
                pReflection->GetInputParameterDesc(i, &paramDesc);

                // SV_VertexID など、システム値はInputLayoutに含めない
                if (paramDesc.SystemValueType != D3D_NAME_UNDEFINED)
                {
                    continue;
                }

                D3D11_INPUT_ELEMENT_DESC elem {};
                elem.SemanticName         = paramDesc.SemanticName;
                elem.SemanticIndex        = paramDesc.SemanticIndex;
                elem.Format               = ResolveFormat(paramDesc.ComponentType, paramDesc.Mask);
                elem.InputSlot            = 0;
                elem.AlignedByteOffset    = D3D11_APPEND_ALIGNED_ELEMENT;
                elem.InputSlotClass       = D3D11_INPUT_PER_VERTEX_DATA;
                elem.InstanceDataStepRate = 0;

                if (elem.Format == DXGI_FORMAT_UNKNOWN)
                {
                    System::Debug::DebugLogger::ErrorToMessageBox(std::string("Unknown format for semantic: ")
                                                                  + paramDesc.SemanticName);
                    return false;
                }

                inputElements.emplace_back(elem);
            }

            // InputLayout生成
            hr = pDevice->CreateInputLayout(inputElements.data(),
                                            static_cast<UINT>(inputElements.size()),
                                            m_pBlob->GetBufferPointer(),
                                            m_pBlob->GetBufferSize(),
                                            m_pInputLayout.ReleaseAndGetAddressOf());

            if (FAILED(hr))
            {
                System::Debug::DebugLogger::ErrorToMessageBox("CreateInputLayout Error");
                return false;
            }

            return true;
        }

        namespace
        {
            // <summary>
            /// D3D_REGISTER_COMPONENT_TYPEとマスクからDXGI_FORMATを解決する
            /// </summary>
            /// <param name="componentType">コンポーネントの基本的な型</param>
            /// <param name="mask">どのコンポーネントが有効かを示すビットマスク</param>
            /// <returns>
            /// <para>対応するDXGI_FORMAT</para>
            /// <para>解決できない場合はDXGI_FORMAT_UNKNOWN</para>
            /// </returns>
            [[nodiscard]] DXGI_FORMAT ResolveFormat(D3D_REGISTER_COMPONENT_TYPE componentType, BYTE mask)
            {
                if (componentType == D3D_REGISTER_COMPONENT_FLOAT32)
                {
                    if (mask == 0x01)
                    {
                        return DXGI_FORMAT_R32_FLOAT;
                    }
                    if (mask == 0x03)
                    {
                        return DXGI_FORMAT_R32G32_FLOAT;
                    }
                    if (mask == 0x07)
                    {
                        return DXGI_FORMAT_R32G32B32_FLOAT;
                    }
                    if (mask == 0x0F)
                    {
                        return DXGI_FORMAT_R32G32B32A32_FLOAT;
                    }
                }
                if (componentType == D3D_REGISTER_COMPONENT_UINT32)
                {
                    if (mask == 0x01)
                    {
                        return DXGI_FORMAT_R32_UINT;
                    }
                    if (mask == 0x03)
                    {
                        return DXGI_FORMAT_R32G32_UINT;
                    }
                    if (mask == 0x07)
                    {
                        return DXGI_FORMAT_R32G32B32_UINT;
                    }
                    if (mask == 0x0F)
                    {
                        return DXGI_FORMAT_R32G32B32A32_UINT;
                    }
                }
                if (componentType == D3D_REGISTER_COMPONENT_SINT32)
                {
                    if (mask == 0x01)
                    {
                        return DXGI_FORMAT_R32_SINT;
                    }
                    if (mask == 0x03)
                    {
                        return DXGI_FORMAT_R32G32_SINT;
                    }
                    if (mask == 0x07)
                    {
                        return DXGI_FORMAT_R32G32B32_SINT;
                    }
                    if (mask == 0x0F)
                    {
                        return DXGI_FORMAT_R32G32B32A32_SINT;
                    }
                }

                return DXGI_FORMAT_UNKNOWN;
            }
        }  // namespace
    }  // namespace Resources
}  // namespace Graphics