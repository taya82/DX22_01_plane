#pragma once

#include <my/observer_ptr.h>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>
#include <wrl/client.h>

#include "Engine/Common/Noncopyable.h"

namespace Graphics
{
    namespace Resources
    {
        class Shader;

        /// <summary>
        /// 定数バッファへの書き込みを代行するクラス
        /// </summary>
        class BufferWriter : private Common::NonCopyable
        {
        public:
            // 登録・解除
            static void RegisterShader(my::observer_ptr<Shader> shader, const std::string& cbufferName, UINT index);
            static void UnregisterShader(my::observer_ptr<Shader> shader);

            /// <summary>
            /// cbuffer 名に対応する全シェーダーの定数バッファにデータを書き込む
            /// </summary>
            /// <typeparam name="T">書き込むデータの型</typeparam>
            /// <param name="name">HLSLのcbuffer名</param>
            /// <param name="data">書き込むデータ</param>
            template<typename T>
            static void WriteBuffer(const std::string& name, const T& data)
            {
                //実際の処理は内部関数で行う
                WriteBufferInternal(name, &data);
            }

        private:
            using CBufferName = std::string;
            using ShaderInfo  = std::pair<my::observer_ptr<Shader>, UINT>;  // シェーダーとバッファインデックスのペア

        private:
            static inline std::unordered_map<CBufferName, std::vector<ShaderInfo>> s_bufferMap;

            static inline std::shared_mutex s_mutex;

        private:
            BufferWriter() = delete;

            static void WriteBufferInternal(const std::string& name, const void* data);
        };
    }  // namespace Resources
}  // namespace Graphics