#pragma once

#include <memory>
#include <my/observer_ptr.h>
#include <shared_mutex>
#include <unordered_map>

#include "TextureContainer.h"
#include "TextureID.h"
#include "common/Singleton.h"
#include "system/TaskHandle.h"

namespace Graphics
{
    namespace Assets
    {
        class TextureAsset;

        /// <summary>
        /// <para>テクスチャを管理するクラス</para>
        /// <para>テクスチャの実データはコンテナに格納し、テクスチャアセットの管理を行う</para>
        /// </summary>
        class TextureManager : public Common::Singleton<TextureManager>
        {
            friend class Common::Singleton<TextureManager>;

        private:
            using TextureAssetCache = std::unordered_map<std::string, std::weak_ptr<const TextureAsset>>;

        private:
            // テクスチャの実データを格納するコンテナ
            Graphics::Resources::TextureContainer m_container;
            // アセットのキャッシュ
            TextureAssetCache m_textureAssets;

            Graphics::Resources::TextureID m_id;

            mutable std::shared_mutex m_mtx;

            // 解放タスク管理
            std::vector<System::TaskHandle<void>> m_releaseTasks;
            std::mutex m_releaseTasksMtx;

        private:
            TextureManager();
            ~TextureManager() = default;

        public:
            void OnDispose();

            // テクスチャをロード
            [[nodiscard]] std::shared_ptr<const TextureAsset> Load(const std::string& fileName);
            [[nodiscard]] std::shared_ptr<const TextureAsset>
                LoadFromMemory(my::observer_ptr<const unsigned char> pData, int len, const std::string& cacheKey);

            // テクスチャの解放依頼
            void Release(Graphics::Resources::TextureID id, const std::string& key);

            void Bind(const std::shared_ptr<const TextureAsset>& asset) const;
        };
    }  // namespace Assets
}  // namespace Graphics