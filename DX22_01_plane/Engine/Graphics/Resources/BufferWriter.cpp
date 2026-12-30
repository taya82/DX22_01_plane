//インクルード=================================================
#include "BufferWriter.h"

#include <map>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <vector>

#include "Engine/System/Render/Device.h"
#include "Shader.h"

namespace Graphics
{
    namespace Resources
    {
        namespace
        {
            /// <summary>
            /// 同じデータを受け取る定数バッファと、その使用者を保持する構造体
            /// </summary>
            struct SharedBuffer
            {
                UINT byteWidth;
                Microsoft::WRL::ComPtr<ID3D11Buffer> buffer;
                std::vector<my::observer_ptr<Shader>> shaders;
            };

            // WorldBufferなどは同名でもシェーダーによって必要な行列数が異なる。
            std::map<std::string, std::vector<SharedBuffer>, std::less<>> g_buffers;
            std::shared_mutex g_mutex;
        }  // namespace

        /// <summary>
        /// シェーダーを登録し、対応する定数バッファがなければ生成する
        /// </summary>
        /// <param name="shader">登録するシェーダー</param>
        /// <param name="name">HLSLのcbuffer名</param>
        /// <param name="byteWidth">リフレクションから取得したバッファサイズ</param>
        /// <returns>シェーダーに設定する定数バッファ。生成に失敗した場合はnullptr</returns>
        Microsoft::WRL::ComPtr<ID3D11Buffer> BufferWriter::RegisterShader(my::observer_ptr<Shader> shader, const char* name, UINT byteWidth)
        {
            std::unique_lock lock(g_mutex);
            auto& buffers = g_buffers[name];
            for (auto& entry : buffers)
            {
                if (entry.byteWidth == byteWidth)
                {
                    entry.shaders.emplace_back(shader);
                    return entry.buffer;
                }
            }

            D3D11_BUFFER_DESC desc {};
            desc.ByteWidth = byteWidth;
            desc.Usage     = D3D11_USAGE_DEFAULT;
            desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

            const std::vector<unsigned char> zeros(byteWidth, 0);
            D3D11_SUBRESOURCE_DATA initialData {};
            initialData.pSysMem = zeros.data();

            Microsoft::WRL::ComPtr<ID3D11Buffer> buffer;
            const auto device = System::Render::GetDevice();
            if (!device || FAILED(device->CreateBuffer(&desc, &initialData, buffer.GetAddressOf())))
            {
                return nullptr;
            }

            buffers.push_back({byteWidth, buffer, {shader}});
            return buffer;
        }

        /// <summary>
        /// シェーダーの登録を解除し、使用者がいなくなった定数バッファを解放する
        /// </summary>
        /// <param name="shader">解除するシェーダー</param>
        void BufferWriter::UnregisterShader(my::observer_ptr<Shader> shader)
        {
            std::unique_lock lock(g_mutex);
            for (auto& [name, buffers] : g_buffers)
            {
                for (auto& entry : buffers)
                {
                    std::erase(entry.shaders, shader);
                }
                std::erase_if(buffers,
                              [](const auto& entry)
                              {
                                  return entry.shaders.empty();
                              });
            }
            std::erase_if(g_buffers,
                          [](const auto& pair)
                          {
                              return pair.second.empty();
                          });
        }

        /// <summary>
        /// cbuffer名とサイズごとに1回だけデータを書き込む内部関数
        /// </summary>
        /// <param name="name">HLSLのcbuffer名</param>
        /// <param name="data">書き込むデータ</param>
        /// <param name="size">書き込み元のバイト数</param>
        void BufferWriter::WriteBufferInternal(std::string_view name, const void* data, std::size_t size)
        {
            std::shared_lock lock(g_mutex);
            const auto it = g_buffers.find(name);
            if (it == g_buffers.end())
            {
                return;
            }

            const auto context = System::Render::GetDeviceContext();
            if (!context)
            {
                return;
            }

            for (const auto& entry : it->second)
            {
                // UpdateSubresourceは定数バッファ全体を読み取るため、入力より大きなバッファには転送しない。
                if (entry.byteWidth <= size)
                {
                    context->UpdateSubresource(entry.buffer.Get(), 0, nullptr, data, 0, 0);
                }
            }
        }
    }  // namespace Resources
}  // namespace Graphics
