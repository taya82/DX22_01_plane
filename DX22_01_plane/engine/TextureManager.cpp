//インクルード=================================================
#include "TextureManager.h"

#include "System/debug/DebugLogger.h"
#include "Texture.h"
#include "TextureAsset.h"

// API
#include "api/ThreadPoolAPI.h"

using Texture = Graphics::Resources::Texture;

namespace Graphics
{
    namespace Assets
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        TextureManager::TextureManager() :
            m_id(0)
        {}

        /// <summary>
        /// 解放タスクの完了を待つ
        /// </summary>
        void TextureManager::OnDispose()
        {
            std::lock_guard<std::mutex> lock(m_releaseTasksMtx);

            for (auto& task : m_releaseTasks)
            {
                if (task.future.valid())
                {
                    task.Wait();
                }
            }

            m_releaseTasks.clear();
        }

        /// <summary>
        /// テクスチャのロード
        /// </summary>
        /// <param name="fileName">テクスチャのファイルパス</param>
        /// <returns>
        /// <para>ロードしたテクスチャのアセットのポインタ</para>
        /// <para>失敗したら nullptr を返す</para>
        /// </returns>
        std::shared_ptr<const TextureAsset> TextureManager::Load(const std::string& fileName)
        {
            {
                std::shared_lock<std::shared_mutex> lock(m_mtx);

                // キャッシュのチェック
                if (const auto it = m_textureAssets.find(fileName); it != m_textureAssets.end())
                {
                    if (std::shared_ptr<const TextureAsset> asset = it->second.lock())
                    {
                        return asset;
                    }
                }
            }

            std::unique_lock<std::shared_mutex> lock(m_mtx);

            // ダブルチェック
            if (const auto it = m_textureAssets.find(fileName); it != m_textureAssets.end())
            {
                if (std::shared_ptr<const TextureAsset> asset = it->second.lock())
                {
                    return asset;
                }

                // 期限切れを即時クリーンアップ
                m_textureAssets.erase(it);
            }

            // テクスチャのサイズ（テクスチャアセット用）
            int width  = 0;
            int height = 0;

            // テクスチャのロード
            std::unique_ptr<Texture> texture = std::make_unique<Texture>(Texture::PassKey());
            if (const bool result = texture->Load(fileName, width, height); result == false)
            {
                return nullptr;
            }

            m_id++;  // 新しいIDを発行

            // コンテナに格納
            m_container.AddTexture(m_id, std::move(texture));

            // アセットの作成
            std::shared_ptr<const TextureAsset> asset =
                std::make_shared<const TextureAsset>(TextureAsset::PassKey(), m_id, fileName, width, height, *this);
            m_textureAssets.emplace(fileName, asset);

            return asset;
        }

        /// <summary>
        /// メモリからのテクスチャのロード
        /// </summary>
        /// <param name="pData">テクスチャの先頭データ</param>
        /// <param name="len">データの長さ</param>
        /// <param name="cacheKey">キャッシュ用の独自キー</param>
        /// <returns>
        /// <para>ロードしたテクスチャのポインタ</para>
        /// <para>失敗したら nullptr を返す</para>
        /// </returns>
        std::shared_ptr<const TextureAsset> TextureManager::LoadFromMemory(my::observer_ptr<const unsigned char> pData,
                                                                           int len,
                                                                           const std::string& cacheKey)
        {
            {
                std::shared_lock<std::shared_mutex> lock(m_mtx);

                // キャッシュのチェック
                if (const auto it = m_textureAssets.find(cacheKey); it != m_textureAssets.end())
                {
                    if (std::shared_ptr<const TextureAsset> asset = it->second.lock())
                    {
                        return asset;
                    }
                }
            }

            std::unique_lock<std::shared_mutex> lock(m_mtx);

            // ダブルチェック
            if (const auto it = m_textureAssets.find(cacheKey); it != m_textureAssets.end())
            {
                if (std::shared_ptr<const TextureAsset> asset = it->second.lock())
                {
                    return asset;
                }

                // 期限切れを即時クリーンアップ
                m_textureAssets.erase(it);
            }

            // テクスチャのサイズ（テクスチャアセット用）
            int width  = 0;
            int height = 0;

            // テクスチャのロード
            std::unique_ptr<Texture> texture(new Graphics::Resources::Texture(Texture::PassKey()));
            if (const bool result = texture->LoadFromMemory(pData, len, width, height); result == false)
            {
                return nullptr;
            }

            m_id++;  // 新しいIDを発行

            // コンテナに格納
            m_container.AddTexture(m_id, std::move(texture));

            // アセットの作成
            std::shared_ptr<const TextureAsset> asset =
                std::make_shared<const TextureAsset>(TextureAsset::PassKey(), m_id, cacheKey, width, height, *this);
            m_textureAssets.emplace(cacheKey, asset);

            return asset;
        }

        /// <summary>
        /// テクスチャの解放依頼
        /// </summary>
        /// <param name="id">解放するテクスチャのID</param>
        /// <param name="key">キャッシュの削除をするテクスチャアセットのキー</param>
        void TextureManager::Release(Graphics::Resources::TextureID id, const std::string& key)
        {
            auto handle = API::ThreadPool().Enqueue(
                [this, id, key]()
                {
                    std::unique_lock<std::shared_mutex> lock(m_mtx);

                    m_container.RemoveTexture(id);

                    if (const auto it = m_textureAssets.find(key); it != m_textureAssets.end())
                    {
                        if (it->second.expired())
                        {
                            m_textureAssets.erase(it);
                        }
                    }
                });

            std::lock_guard<std::mutex> lock(m_releaseTasksMtx);
            m_releaseTasks.emplace_back(std::move(handle));
        }

        /// <summary>
        /// テクスチャをバインドする
        /// </summary>
        /// <param name="asset">バインドするテクスチャのアセット</param>
        void TextureManager::Bind(const std::shared_ptr<const TextureAsset>& asset) const
        {
            if (!asset)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("TextureManager::Bind - Invalid asset");
                return;
            }

            std::shared_lock lock(m_mtx);

            my::observer_ptr<const Texture> texture = m_container.FindTexture(asset->GetId());
            if (texture)
            {
                texture->Bind();
            }
        }
    }  // namespace Assets
}  // namespace Graphics