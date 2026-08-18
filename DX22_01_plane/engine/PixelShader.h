#pragma once

#include "Shader.h"

namespace Graphics
{
    namespace Assets
    {
        class ShaderManager;
    }

    namespace Resources
    {
        /// <summary>
        /// ピクセルシェーダーを表すクラス
        /// </summary>
        class PixelShader : public Shader
        {
        public:
            /// <summary>
            /// ShaderManager だけがこのクラスのインスタンスを生成・破棄できるようにするための鍵クラス
            /// </summary>
            class PassKey
            {
                friend class Graphics::Assets::ShaderManager;

            private:
                explicit PassKey() = default;
            };

        public:
            // 鍵を持っている人だけが、このオブジェクトを生成できる
            explicit PixelShader(PassKey) {}
            ~PixelShader() = default;

            // シェーダーの生成
            [[nodiscard]] bool Create(const std::string& filePath, const std::string& entryPoint = "main") override;

            void Bind() const override;
            static void Unbind();

        private:
            ComPtr<ID3D11PixelShader> m_pPixelShader;
        };
    }  // namespace Resources
}  // namespace Graphics