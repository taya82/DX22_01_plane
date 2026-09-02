#pragma once

#include <string>

#include "ShaderID.h"

namespace Graphics
{
    namespace Assets
    {
        class ShaderManager;

        /// <summary>
        /// シェーダーの情報を持つクラス
        /// </summary>
        class ShaderAsset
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

        public:
            ShaderAsset(PassKey,
                        Graphics::Resources::ShaderID id,
                        const std::string& name,
                        const std::string& entryPoint,
                        ShaderManager& manager);
            ~ShaderAsset();

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetId() const -> Graphics::Resources::ShaderID
            {
                return m_shaderID;
            }

            [[nodiscard]] auto GetName() const -> const std::string&
            {
                return m_name;
            }

            [[nodiscard]] auto GetEntryPoint() const -> const std::string&
            {
                return m_entryPoint;
            }

        private:
            Graphics::Resources::ShaderID m_shaderID;
            std::string m_name;
            std::string m_entryPoint;

            ShaderManager& m_manager;
        };
    }  // namespace Assets
}  // namespace Graphics