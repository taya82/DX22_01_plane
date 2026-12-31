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
        class Texture : private Common::NonCopyable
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

            /// <summary>
            /// テクスチャアセットの初期化データ
            /// </summary>
            struct Data
            {
                Graphics::Resources::TextureID id = 0;
                std::string name;
                int width                                       = 0;
                int height                                      = 0;
                my::observer_ptr<ID3D11ShaderResourceView> pSRV = nullptr;
            };

        public:
            Texture(PassKey, Data data, TextureManager& manager);
            ~Texture();

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetId() const -> Graphics::Resources::TextureID
            {
                return m_data.id;
            }

            [[nodiscard]] auto GetName() const -> const std::string&
            {
                return m_data.name;
            }

            [[nodiscard]] auto GetWidth() const -> int
            {
                return m_data.width;
            }

            [[nodiscard]] auto GetHeight() const -> int
            {
                return m_data.height;
            }

            /// <summary>
            /// Graphics::Resources::Textureが所有するSRVを参照する。描画が完了するまでアセットを保持すること。
            /// </summary>
            [[nodiscard]] auto GetShaderResourceView() const -> my::observer_ptr<ID3D11ShaderResourceView>
            {
                return m_data.pSRV;
            }

        private:
            Data m_data;
            TextureManager& m_manager;
        };
    }  // namespace Assets
}  // namespace Graphics