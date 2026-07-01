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
        /// 頂点シェーダーを表すクラス
        /// </summary>
        class VertexShader : public Shader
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

        private:
            ComPtr<ID3D11VertexShader> m_pVertexShader;
            ComPtr<ID3D11InputLayout> m_pInputLayout;

        private:
            // リフレクションからInputLayoutを自動生成
            [[nodiscard]] bool CreateInputLayoutFromReflection();

            // ComponentTypeとMaskからDXGI_FORMATを解決する
            [[nodiscard]] static DXGI_FORMAT ResolveFormat(D3D_REGISTER_COMPONENT_TYPE componentType, BYTE mask);

        public:
            // 鍵を持っている人だけが、このオブジェクトを生成できる
            explicit VertexShader(PassKey) {}
            ~VertexShader() = default;

            // シェーダーの生成
            [[nodiscard]] bool Create(const std::string& filePath, const std::string& entryPoint = "main") override;

            void Bind() const override;
            static void Unbind();
        };
    }  // namespace Resources
}  // namespace Graphics