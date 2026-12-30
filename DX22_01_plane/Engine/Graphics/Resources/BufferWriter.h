#pragma once

#include <d3d11.h>

#include <my/observer_ptr.h>
#include <string_view>
#include <wrl/client.h>

#include "Engine/Common/Noncopyable.h"

namespace Graphics
{
    namespace Resources
    {
        class Shader;

        /// <summary>
        /// 同じ名前とサイズの定数バッファをシェーダー間で共有し、書き込みを代行するクラス
        /// </summary>
        class BufferWriter : private Common::NonCopyable
        {
        public:
            // 登録・解除
            [[nodiscard]] static Microsoft::WRL::ComPtr<ID3D11Buffer> RegisterShader(my::observer_ptr<Shader> shader,
                                                                                     const char* name,
                                                                                     UINT byteWidth);
            static void UnregisterShader(my::observer_ptr<Shader> shader);

            /// <summary>
            /// cbuffer 名に対応する定数バッファにデータを書き込む
            /// </summary>
            /// <typeparam name="T">書き込むデータの型</typeparam>
            /// <param name="name">HLSLのcbuffer名</param>
            /// <param name="data">書き込むデータ</param>
            template<typename T>
            static void WriteBuffer(std::string_view name, const T& data)
            {
                WriteBufferInternal(name, &data, sizeof(data));
            }

        private:
            BufferWriter() = delete;

            static void WriteBufferInternal(std::string_view name, const void* data, std::size_t size);
        };
    }  // namespace Resources
}  // namespace Graphics
