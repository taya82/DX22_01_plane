#pragma once

#include <string>

#include "TextureID.h"

namespace Graphics
{
    namespace Assets
    {
        class TextureManager;

        /// <summary>
        /// テクスチャの情報を持つクラス
        /// </summary>
        class TextureAsset
        {
        public:
            /// <summary>
            /// TextureManager だけがこのクラスのインスタンスを生成できるようにするための鍵クラス
            /// </summary>
            class PassKey
            {
                friend class TextureManager;

            private:
                explicit PassKey() = default;
            };

        public:
            TextureAsset(PassKey,
                         Graphics::Resources::TextureID id,
                         const std::string& name,
                         int width,
                         int height,
                         TextureManager& manager);
            ~TextureAsset();

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetId() const -> Graphics::Resources::TextureID
            {
                return m_textureID;
            }

            [[nodiscard]] auto GetName() const -> const std::string&
            {
                return m_name;
            }

            [[nodiscard]] auto GetWidth() const -> int
            {
                return m_width;
            }

            [[nodiscard]] auto GetHeight() const -> int
            {
                return m_height;
            }

        private:
            Graphics::Resources::TextureID m_textureID;
            std::string m_name;
            int m_width;
            int m_height;

            TextureManager& m_manager;
        };
    }  // namespace Assets
}  // namespace Graphics