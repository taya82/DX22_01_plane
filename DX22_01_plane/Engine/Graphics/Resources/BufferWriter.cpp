//インクルード=================================================
#include "BufferWriter.h"

#include "Shader.h"

namespace Graphics
{
    namespace Resources
    {
        /// <summary>
        /// シェーダーの定数バッファを cbuffer 名をキーとして登録する
        /// </summary>
        /// <param name="shader">登録するシェーダー</param>
        /// <param name="cbufferName">HLSLのcbuffer名</param>
        /// <param name="index">定数バッファのインデックス</param>
        void BufferWriter::RegisterShader(my::observer_ptr<Shader> shader, const std::string& cbufferName, UINT index)
        {
            std::unique_lock lock(s_mutex);

            s_bufferMap[cbufferName].emplace_back(shader, index);
        }

        /// <summary>
        /// シェーダーの登録を解除する
        /// </summary>
        /// <param name="shader">解除するシェーダー</param>
        void BufferWriter::UnregisterShader(my::observer_ptr<Shader> shader)
        {
            std::unique_lock lock(s_mutex);

            for (auto& [name, list] : s_bufferMap)
            {
                list.erase(std::remove_if(list.begin(),
                                          list.end(),
                                          [shader](const auto& pair)
                                          {
                                              return pair.first == shader;
                                          }),
                           list.end());
            }
        }

        /// <summary>
        /// cbuffer 名に対応する全シェーダーの定数バッファにデータを書き込む内部関数
        /// </summary>
        /// <param name="name">HLSLのcbuffer名</param>
        /// <param name="data">書き込むデータ</param>
        void BufferWriter::WriteBufferInternal(const std::string& name, const void* data)
        {
            std::shared_lock lock(s_mutex);

            auto it = s_bufferMap.find(name);
            if (it == s_bufferMap.end())
            {
                return;
            }

            for (const auto& [shader, index] : it->second)
            {
                shader->WriteBuffer(index, my::observer_ptr(data));
            }
        }
    }  // namespace Resources
}  // namespace Graphics