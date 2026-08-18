#pragma once

#include <d3d11.h>

#include <my/observer_ptr.h>
#include <string>
#include <vector>
#include <wrl/client.h>

#include "common/NonCopyable.h"

using Microsoft::WRL::ComPtr;

namespace Graphics
{
    namespace Resources
    {
        /// <summary>
        /// シェーダーの基底クラス
        /// </summary>
        class Shader : private Common::NonCopyable
        {
        public:
            Shader() = default;
            virtual ~Shader();

            // シェーダーの生成
            [[nodiscard]] virtual bool Create(const std::string& filePath, const std::string& entryPoint) = 0;

            // 定数バッファの書き込み
            void WriteBuffer(UINT slot, my::observer_ptr<const void> pData);
            // シェーダーを描画に使用
            virtual void Bind() const = 0;

        protected:
            ComPtr<ID3DBlob> m_pBlob;  // シェーダーバイナリデータを保持するBlob
            std::vector<ComPtr<ID3D11Buffer>> m_buffers;
            std::vector<UINT> m_bufferSlots;

        protected:
            [[nodiscard]] bool Compile(const std::string& filePath,
                                       const std::string& entryPoint,
                                       const std::string& shaderModel);

        private:
            // 定数バッファの生成
            bool CreateConstantBuffers();
        };
    }  // namespace Resources
}  // namespace Graphics
