#pragma once

#include <string>

#include "Engine/Graphics/Resources/ShaderID.h"

namespace Graphics
{
    namespace Assets
    {
        class ShaderManager;

        /// <summary>
        /// シェーダーの情報を持つクラス
        /// </summary>
        class Shader
        {
        public:
            /// <summary>
            /// ShaderManager だけがこのクラスのインスタンスを生成できるようにするための鍵クラス
            /// </summary>
            class PassKey
            {
                friend class ShaderManager;

            private:
                explicit PassKey() = default;
            };

            /// <summary>
            /// シェーダーアセットの初期化データ
            /// </summary>
            struct Data
            {
                Graphics::Resources::ShaderID id = 0;
                std::string name;
                std::string entryPoint;
            };

        public:
            Shader(PassKey, Data data, ShaderManager& manager);
            ~Shader();

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetId() const -> Graphics::Resources::ShaderID
            {
                return m_data.id;
            }

            [[nodiscard]] auto GetName() const -> const std::string&
            {
                return m_data.name;
            }

            [[nodiscard]] auto GetEntryPoint() const -> const std::string&
            {
                return m_data.entryPoint;
            }

        private:
            Data m_data;
            ShaderManager& m_manager;
        };
    }  // namespace Assets
}  // namespace Graphics