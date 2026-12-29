#pragma once

#include <my/observer_ptr.h>
#include <string>

#include "Engine/Common/Noncopyable.h"
#include "Engine/Graphics/Resources/TextureID.h"

struct ID3D11ShaderResourceView;

namespace Graphics
{
    namespace Assets
    {
        class TextureManager;

        /// <summary>
        /// テクスチャの情報を持つクラス
        /// </summary>
        class TextureAsset : private Common::NonCopyable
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
                         my::observer_ptr<ID3D11ShaderResourceView> srv,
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

            /// <summary>
            /// Textureが所有するSRVを参照する。描画が完了するまでアセットを保持すること。
            /// </summary>
            [[nodiscard]] auto GetShaderResourceView() const -> my::observer_ptr<ID3D11ShaderResourceView>
            {
                return m_pSRV;
            }

        private:
            Graphics::Resources::TextureID m_textureID;
            std::string m_name;
            int m_width;
            int m_height;
            my::observer_ptr<ID3D11ShaderResourceView> m_pSRV;

            TextureManager& m_manager;
        };
    }  // namespace Assets
}  // namespace Graphics