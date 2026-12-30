//インクルード=================================================
#include "TextureManager.h"

#include <utility>

#include "Engine/Graphics/Resources/Texture.h"
#include "Engine/System/Debug/Logger.h"

// API
#include "Engine/API/ThreadPoolAPI.h"

using ResourceTexture = Graphics::Resources::Texture;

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
        /// 一時保持しているアセットを解放し、解放タスクの完了を待つ
        /// </summary>
        void TextureManager::OnDispose()
        {
            // 強参照の破棄でRelease()が呼ばれるため、解放タスクのロックを取る前に行う。
            m_preloadedAssets.Dispose();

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
        /// テクスチャをロードし、シーンの初期化完了まで一時保持する
        /// </summary>
        /// <param name="fileName">テクスチャのファイルパス</param>
        /// <returns>アセットを保持できた場合はtrue、失敗した場合はfalse</returns>
        bool TextureManager::Preload(const std::string& fileName)
        {
            return m_preloadedAssets.Load(
                [&]()
                {
                    return Load(fileName);
                });
        }

        /// <summary>
        /// メモリからテクスチャをロードし、シーンの初期化完了まで一時保持する
        /// </summary>
        /// <param name="pData">テクスチャの先頭データ</param>
        /// <param name="len">データの長さ</param>
        /// <param name="cacheKey">キャッシュ用の独自キー</param>
        /// <returns>アセットを保持できた場合はtrue、失敗した場合はfalse</returns>
        bool TextureManager::PreloadFromMemory(my::observer_ptr<const unsigned char> pData, int len, const std::string& cacheKey)
        {
            return m_preloadedAssets.Load(
                [&]()
                {
                    return LoadFromMemory(pData, len, cacheKey);
                });
        }

        /// <summary>
        /// ロード済みのテクスチャを取得する。取得後もReleasePreloadedAssetsを呼ぶまで一時保持を継続する。
        /// </summary>
        /// <param name="key">ファイルパス、またはメモリ読み込み時に指定したキャッシュキー</param>
        /// <returns>アセットの共有ポインタ。未登録または期限切れの場合はnullptr</returns>
        std::shared_ptr<const Texture> TextureManager::Get(const std::string& key) const
        {
            return FindByKey(key);
        }

        /// <summary>
        /// テクスチャのロード
        /// </summary>
        /// <param name="fileName">テクスチャのファイルパス</param>
        /// <returns>
        /// <para>ロードしたテクスチャのアセットのポインタ</para>
        /// <para>失敗したら nullptr を返す</para>
        /// </returns>
        std::shared_ptr<const Texture> TextureManager::Load(const std::string& fileName)
        {
            if (auto asset = FindByKey(fileName))
            {
                return asset;
            }

            // テクスチャのロード
            std::unique_ptr<ResourceTexture> texture = std::make_unique<ResourceTexture>(ResourceTexture::PassKey());

            auto buildResult = texture->Load(fileName);
            if (!buildResult)
            {
                return nullptr;
            }

            return RegisterTexture(std::move(texture), fileName, std::move(*buildResult));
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
        std::shared_ptr<const Texture> TextureManager::LoadFromMemory(my::observer_ptr<const unsigned char> pData,
                                                                      int len,
                                                                      const std::string& cacheKey)
        {
            if (auto asset = FindByKey(cacheKey))
            {
                return asset;
            }

            // テクスチャのロード
            std::unique_ptr<ResourceTexture> texture = std::make_unique<ResourceTexture>(ResourceTexture::PassKey());

            auto buildResult = texture->LoadFromMemory(pData, len);
            if (!buildResult)
            {
                return nullptr;
            }

            return RegisterTexture(std::move(texture), cacheKey, std::move(*buildResult));
        }

        /// <summary>
        /// メッシュに内蔵された非圧縮テクスチャのロード
        /// </summary>
        /// <param name="pixels">BGRA8形式のピクセルデータ</param>
        /// <param name="width">画像の幅</param>
        /// <param name="height">画像の高さ</param>
        /// <param name="cacheKey">キャッシュ用の独自キー</param>
        /// <returns>
        /// <para>ロードしたテクスチャのポインタ</para>
        /// <para>失敗したら nullptr を返す</para>
        /// </returns>
        std::shared_ptr<const Texture> TextureManager::LoadFromBGRA(std::span<const unsigned char> pixels,
                                                                    unsigned int width,
                                                                    unsigned int height,
                                                                    const std::string& cacheKey)
        {
            if (auto asset = FindByKey(cacheKey))
            {
                return asset;
            }

            // テクスチャのロード
            std::unique_ptr<ResourceTexture> texture = std::make_unique<ResourceTexture>(ResourceTexture::PassKey());

            auto buildResult = texture->LoadFromBGRA(pixels, width, height);
            if (!buildResult)
            {
                return nullptr;
            }

            return RegisterTexture(std::move(texture), cacheKey, std::move(*buildResult));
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
        void TextureManager::Bind(const std::shared_ptr<const Texture>& asset) const
        {
            if (!asset)
            {
                System::Debug::Logger::ErrorToMessageBox("TextureManager::Bind - Invalid asset");
                return;
            }

            std::shared_lock lock(m_mtx);

            my::observer_ptr<const ResourceTexture> texture = m_container.FindTexture(asset->GetId());
            if (texture)
            {
                texture->Bind();
            }
        }

        /// <summary>
        /// キャッシュキーに対応するアセットを取得する内部関数
        /// </summary>
        /// <param name="cacheKey">アセットのキャッシュキー</param>
        /// <returns>アセットの共有ポインタ。未登録または期限切れの場合はnullptr</returns>
        std::shared_ptr<const Texture> TextureManager::FindByKey(const std::string& cacheKey) const
        {
            std::shared_lock lock(m_mtx);
            const auto it = m_textureAssets.find(cacheKey);
            return it != m_textureAssets.end() ? it->second.lock() : nullptr;
        }

        /// <summary>
        /// 読み込んだテクスチャをコンテナに格納し、SRVを参照するアセットを登録する内部関数
        /// </summary>
        /// <param name="texture">ロード済みのテクスチャ</param>
        /// <param name="cacheKey">ファイルパスまたはメモリ読み込み時のキャッシュキー</param>
        /// <param name="buildResult">テクスチャの構築結果</param>
        /// <returns>読み込み中に同じキーで登録されたアセットがあれば、そのアセットを返す</returns>
        std::shared_ptr<const Texture> TextureManager::RegisterTexture(std::unique_ptr<ResourceTexture> texture,
                                                                       const std::string& cacheKey,
                                                                       Graphics::Data::TextureBuildResult buildResult)
        {
            std::unique_lock<std::shared_mutex> lock(m_mtx);

            // ダブルチェック
            if (const auto it = m_textureAssets.find(cacheKey); it != m_textureAssets.end())
            {
                if (std::shared_ptr<const Texture> asset = it->second.lock())
                {
                    return asset;
                }

                // 期限切れを即時クリーンアップ
                m_textureAssets.erase(it);
            }

            m_id++;  // 新しいIDを発行

            Texture::Data data;
            data.id     = m_id;
            data.name   = cacheKey;
            data.width  = buildResult.width;
            data.height = buildResult.height;
            data.pSRV   = buildResult.pSRV;

            // コンテナに格納
            m_container.AddTexture(m_id, std::move(texture));

            // アセットの作成
            std::shared_ptr<const Texture> asset = std::make_shared<const Texture>(Texture::PassKey(), std::move(data), *this);
            m_textureAssets.emplace(cacheKey, asset);

            return asset;
        }
    }  // namespace Assets
}  // namespace Graphics
