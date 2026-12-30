#pragma once

#include <memory>
#include <mutex>
#include <my/observer_ptr.h>
#include <shared_mutex>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>

#include "Engine/Common/AssetPreloadStore.h"
#include "Engine/Common/Singleton.h"
#include "Engine/Graphics/Data/TextureBuildResult.h"
#include "Engine/Graphics/Resources/TextureContainer.h"
#include "Engine/Graphics/Resources/TextureID.h"
#include "Engine/System/Thread/TaskHandle.h"
#include "Texture.h"

namespace Graphics
{
    namespace Assets
    {
        /// <summary>
        /// <para>テクスチャを管理するクラス</para>
        /// <para>テクスチャの実データはコンテナに格納し、テクスチャアセットの管理を行う</para>
        /// </summary>
        class TextureManager : public Common::Singleton<TextureManager>
        {
            friend class Common::Singleton<TextureManager>;

        public:
            void OnDispose();

            // テクスチャをロードし、その場で共有ポインタを取得する
            [[nodiscard]] std::shared_ptr<const Texture> Load(const std::string& fileName);
            [[nodiscard]] std::shared_ptr<const Texture> LoadFromMemory(my::observer_ptr<const unsigned char> pData,
                                                                        int len,
                                                                        const std::string& cacheKey);

            // メッシュに内蔵された非圧縮テクスチャをロード
            [[nodiscard]] std::shared_ptr<const Texture> LoadFromBGRA(std::span<const unsigned char> pixels,
                                                                      unsigned int width,
                                                                      unsigned int height,
                                                                      const std::string& cacheKey);

            // テクスチャを事前ロードし、シーンの初期化完了まで一時保持する
            [[nodiscard]] bool Preload(const std::string& fileName);
            [[nodiscard]] bool PreloadFromMemory(my::observer_ptr<const unsigned char> pData, int len, const std::string& cacheKey);

            // ファイル名またはメモリ読み込み時に指定したcacheKeyでロード済みテクスチャを取得する
            [[nodiscard]] std::shared_ptr<const Texture> Get(const std::string& key) const;

            // テクスチャの解放依頼
            void Release(Graphics::Resources::TextureID id, const std::string& key);

            void Bind(const std::shared_ptr<const Texture>& asset) const;

            /// <summary>
            /// シーンの初期化完了後に、事前ロードしたアセットの一時保持を解除する。
            /// </summary>
            /// <remarks>ロード失敗・キャンセル時は、ロードタスクの終了後に呼ぶ。</remarks>
            void ReleasePreloadedAssets()
            {
                m_preloadedAssets.Clear();
            }

        private:
            using TextureCache = std::unordered_map<std::string, std::weak_ptr<const Texture>>;

        private:
            // テクスチャの実データを格納するコンテナ
            Graphics::Resources::TextureContainer m_container;

            // アセットのキャッシュ
            TextureCache m_textureAssets;

            Graphics::Resources::TextureID m_id;

            mutable std::shared_mutex m_mtx;

            // 解放タスク管理
            std::vector<System::Thread::TaskHandle<void>> m_releaseTasks;
            std::mutex m_releaseTasksMtx;

            // シーンの初期化が完了するまで、アセットを強参照で一時保持する。
            Common::AssetPreloadStore<Texture> m_preloadedAssets;

        private:
            TextureManager();
            ~TextureManager() = default;

            [[nodiscard]] std::shared_ptr<const Texture> FindByKey(const std::string& cacheKey) const;

            [[nodiscard]] std::shared_ptr<const Texture> RegisterTexture(std::unique_ptr<Graphics::Resources::Texture> texture,
                                                                         const std::string& cacheKey,
                                                                         Graphics::Data::TextureBuildResult buildResult);
        };
    }  // namespace Assets
}  // namespace Graphics
