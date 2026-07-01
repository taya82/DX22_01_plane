#pragma once

#include <memory>
#include <my/observer_ptr.h>
#include <unordered_map>

#include "TextureID.h"

namespace Graphics
{
    namespace Resources
    {
        class Texture;

        /// <summary>
        /// テクスチャの実データを格納するクラス
        /// </summary>
        class TextureContainer
        {
        private:
            std::unordered_map<TextureID, std::unique_ptr<Texture>> m_storage;

        public:
            // 追加と削除
            void AddTexture(TextureID id, std::unique_ptr<Texture> texture);
            void RemoveTexture(TextureID id);

            // 取得
            [[nodiscard]] my::observer_ptr<Texture> FindTexture(TextureID id) const;
        };
    }  // namespace Resources
}  // namespace Graphics