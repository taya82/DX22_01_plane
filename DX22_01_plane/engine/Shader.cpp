//インクルード=================================================
#include "Shader.h"
#include <d3dcompiler.h>

#include "BufferWriter.h"
#include "System/Debug/DebugLogger.h"
#include "system/render/RenderSystem.h"

// 外部ライブラリ
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dxguid.lib")

namespace Render = System::Render;

namespace Graphics
{
    namespace Resources
    {
        /// <summary>
        /// BufferWriter から登録解除
        /// </summary>
        Shader::~Shader()
        {
            BufferWriter::UnregisterShader(this);
        }

        /// <summary>
        /// 定数バッファの書き込みを行う
        /// </summary>
        /// <param name="slot">定数バッファのスロット番号</param>
        /// <param name="pData">書き込むデータへのポインタ</param>
        void Shader::WriteBuffer(UINT slot, my::observer_ptr<const void> pData)
        {
            my::observer_ptr<ID3D11DeviceContext> pContext = Render::RenderSystem::GetDeviceContext();
            if (!pContext)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("Shader::WriteBuffer: Failed to get device context.");
                return;
            }

            if (slot < m_buffers.size())
            {
                pContext->UpdateSubresource(m_buffers[slot].Get(), 0, nullptr, pData.get(), 0, 0);
            }
        }

        /// <summary>
        /// シェーダーのコンパイルを行う
        /// </summary>
        /// <param name="filePath">シェーダーファイルのパス</param>
        /// <param name="entryPoint">シェーダーのエントリーポイント関数名</param>
        /// <param name="shaderModel">シェーダーモデル</param>
        /// <returns>コンパイルに成功したかどうか</returns>
        bool Shader::Compile(const std::string& filePath, const std::string& entryPoint, const std::string& shaderModel)
        {
            System::Debug::DebugLogger::Log("Compiling shader: " + filePath);

            UINT compileFlags = 0;

#ifdef _DEBUG
            compileFlags = D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#endif

            // string → wstring 変換
            std::wstring wFilePath(filePath.begin(), filePath.end());

            ComPtr<ID3DBlob> pErrorBlob;
            HRESULT hr = D3DCompileFromFile(wFilePath.c_str(),
                                            nullptr,                            // マクロ定義なし
                                            D3D_COMPILE_STANDARD_FILE_INCLUDE,  // #include対応
                                            entryPoint.c_str(),
                                            shaderModel.c_str(),
                                            compileFlags,
                                            0,
                                            m_pBlob.ReleaseAndGetAddressOf(),
                                            pErrorBlob.GetAddressOf());

            // コンパイル失敗時のエラーメッセージを表示
            if (FAILED(hr) && pErrorBlob)
            {
                System::Debug::DebugLogger::Error(static_cast<const char*>(pErrorBlob->GetBufferPointer()));
                System::Debug::DebugLogger::ErrorToMessageBox("Shader Compile Error : " + filePath);

                return false;
            }

            System::Debug::DebugLogger::Log("Shader compiled successfully: " + filePath);

            return CreateConstantBuffers();
        }

        /// <summary>
        /// 定数バッファの作成を行う内部関数
        /// </summary>
        /// <returns>作成に成功したかどうか</returns>
        bool Shader::CreateConstantBuffers()
        {
            my::observer_ptr<ID3D11Device> pDevice = Render::RenderSystem::GetDevice();

            if (!pDevice)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("CreateConstantBuffers: Device is not available");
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

            // 定数バッファ作成
            D3D11_SHADER_DESC shaderDesc;
            pReflection->GetDesc(&shaderDesc);

            m_buffers.resize(shaderDesc.ConstantBuffers, nullptr);
            m_bufferSlots.resize(shaderDesc.ConstantBuffers, 0);

            for (UINT i = 0; i < shaderDesc.ConstantBuffers; ++i)
            {
                // シェーダーの定数バッファの情報を取得
                D3D11_SHADER_BUFFER_DESC shaderBufDesc;
                my::observer_ptr<ID3D11ShaderReflectionConstantBuffer> pConstantBuffer =
                    pReflection->GetConstantBufferByIndex(i);
                pConstantBuffer->GetDesc(&shaderBufDesc);

                // スロット番号を保存
                D3D11_SHADER_INPUT_BIND_DESC bindDesc;
                pReflection->GetResourceBindingDescByName(shaderBufDesc.Name, &bindDesc);
                m_bufferSlots[i] = bindDesc.BindPoint;

                // 作成するバッファの情報
                D3D11_BUFFER_DESC bufDesc = {};
                bufDesc.ByteWidth         = shaderBufDesc.Size;
                bufDesc.Usage             = D3D11_USAGE_DEFAULT;
                bufDesc.BindFlags         = D3D11_BIND_CONSTANT_BUFFER;

                std::vector<unsigned char> zeroData(shaderBufDesc.Size, 0);
                D3D11_SUBRESOURCE_DATA initialData {};
                initialData.pSysMem = zeroData.data();

                // バッファの作成
                hr = pDevice->CreateBuffer(&bufDesc, &initialData, m_buffers[i].GetAddressOf());
                if (FAILED(hr))
                {
                    System::Debug::DebugLogger::ErrorToMessageBox("CreateBuffer(constant buffer) Error");
                    return false;
                }

                // BufferWriterに登録
                BufferWriter::RegisterShader(this, shaderBufDesc.Name, i);
            }

            return true;
        }
    }  // namespace Resources
}  // namespace Graphics
