//インクルード=================================================
#include "MeshBuffer.h"

#include "System/Debug/DebugLogger.h"
#include "system/render/RenderSystem.h"

#pragma comment(lib, "directxtk.lib")
#pragma comment(lib, "d3d11.lib")

namespace Graphics
{
    namespace Resources
    {
        /// <summary>
        /// <para>バッファの生成</para>
        /// <para>pIndex が nullptr の場合は頂点バッファのみで生成する</para>
        /// </summary>
        /// <param name="desc">バッファ生成に必要な情報</param>
        /// <returns>生成に成功したかどうか</returns>
        bool MeshBuffer::Create(const Description& desc)
        {
            m_desc = desc;

            if (const bool result = CreateVertexBuffer(desc.pVertex, desc.vertexSize, desc.vertexCount, desc.isWrite);
                result == false)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("MeshBuffer: Failed to create vertex buffer.");
                return false;
            }

            if (desc.pIndex && desc.indexCount > 0)
            {
                if (const bool result = CreateIndexBuffer(desc.pIndex, desc.indexSize, desc.indexCount);
                    result == false)
                {
                    System::Debug::DebugLogger::ErrorToMessageBox("MeshBuffer: Failed to create index buffer.");
                    return false;
                }
            }

            return true;
        }

        /// <summary>
        /// 頂点バッファの動的書き換え
        /// </summary>
        /// <param name="pVertex">書き込む頂点データの先頭ポインタ</param>
        /// <returns>書き込みに成功したかどうか</returns>
        bool MeshBuffer::Modify(my::observer_ptr<const void> pVertex)
        {
            if (!m_desc.isWrite)
            {
                System::Debug::DebugLogger::ErrorToMessageBox(
                    "MeshBuffer: Cannot write to a buffer with isWrite=false.");
                return false;
            }

            my::observer_ptr<ID3D11DeviceContext> pContext = System::Render::GetDeviceContext();
            if (!pContext)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("MeshBuffer::Write: Failed to get device context.");
                return false;
            }

            D3D11_MAPPED_SUBRESOURCE mapped {};

            HRESULT hr = pContext->Map(m_pVertexBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
            if (FAILED(hr))
            {
                return false;
            }

            const UINT size = m_desc.vertexSize * m_desc.vertexCount;
            memcpy_s(mapped.pData, size, pVertex.get(), size);
            pContext->Unmap(m_pVertexBuffer.Get(), 0);

            return true;
        }

        /// <summary>
        /// 頂点バッファ・インデックスバッファ・トポロジをコンテキストにセットする
        /// </summary>
        void MeshBuffer::Bind() const
        {
            my::observer_ptr<ID3D11DeviceContext> pContext = System::Render::GetDeviceContext();
            if (!pContext)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("MeshBuffer::Bind: Failed to get device context.");
                return;
            }

            // トポロジーのセット（プリミティブタイプ）
            pContext->IASetPrimitiveTopology(m_desc.topology);

            UINT stride = m_desc.vertexSize;
            UINT offset = 0;
            pContext->IASetVertexBuffers(0, 1, m_pVertexBuffer.GetAddressOf(), &stride, &offset);

            if (m_pIndexBuffer && m_desc.indexCount > 0)
            {
                DXGI_FORMAT format;
                if (m_desc.indexSize == 4)
                {
                    format = DXGI_FORMAT_R32_UINT;
                }
                else
                {
                    format = DXGI_FORMAT_R16_UINT;
                }

                pContext->IASetIndexBuffer(m_pIndexBuffer.Get(), format, 0);
            }
        }

        /// <summary>
        /// 頂点バッファの生成を行う内部関数
        /// </summary>
        /// <param name="pVertex">頂点データの先頭ポインタ</param>
        /// <param name="size">頂点1つのサイズ</param>
        /// <param name="count">頂点の総数</param>
        /// <param name="isWrite">CPU書き込みを許可するか</param>
        /// <returns>生成に成功したかどうか</returns>
        bool MeshBuffer::CreateVertexBuffer(my::observer_ptr<const void> pVertex, UINT size, UINT count, bool isWrite)
        {
            D3D11_BUFFER_DESC bufDesc {};
            bufDesc.ByteWidth      = size * count;
            bufDesc.Usage          = isWrite ? D3D11_USAGE_DYNAMIC : D3D11_USAGE_DEFAULT;
            bufDesc.BindFlags      = D3D11_BIND_VERTEX_BUFFER;
            bufDesc.CPUAccessFlags = isWrite ? D3D11_CPU_ACCESS_WRITE : 0;

            // 静的バッファで初期データがない場合はエラー
            if (pVertex == nullptr && !isWrite)
            {
                System::Debug::DebugLogger::ErrorToMessageBox(
                    "MeshBuffer: Static buffer requires initial vertex data.");
                return false;
            }

            D3D11_SUBRESOURCE_DATA subResource {};
            subResource.pSysMem = pVertex.get();

            my::observer_ptr<ID3D11Device> pDevice = System::Render::GetDevice();
            HRESULT hr =
                pDevice->CreateBuffer(&bufDesc, pVertex ? &subResource : nullptr, m_pVertexBuffer.GetAddressOf());

            return SUCCEEDED(hr);
        }

        /// <summary>
        /// インデックスバッファの生成を行う内部関数
        /// </summary>
        /// <param name="pIndex">インデックスデータの先頭ポインタ</param>
        /// <param name="size">インデックス1つのサイズ（2 or 4）</param>
        /// <param name="count">インデックスの総数</param>
        /// <returns>生成に成功したかどうか</returns>
        bool MeshBuffer::CreateIndexBuffer(my::observer_ptr<const void> pIndex, UINT size, UINT count)
        {
            if (size != 2 && size != 4)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("MeshBuffer: Index size must be 2 or 4.");
                return false;
            }

            D3D11_BUFFER_DESC bufDesc {};
            bufDesc.ByteWidth = size * count;
            bufDesc.Usage     = D3D11_USAGE_DEFAULT;
            bufDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;

            D3D11_SUBRESOURCE_DATA subResource {};
            subResource.pSysMem = pIndex.get();

            my::observer_ptr<ID3D11Device> pDevice = System::Render::GetDevice();
            HRESULT hr = pDevice->CreateBuffer(&bufDesc, &subResource, m_pIndexBuffer.GetAddressOf());

            return SUCCEEDED(hr);
        }
    }  // namespace Resources
}  // namespace Graphics
