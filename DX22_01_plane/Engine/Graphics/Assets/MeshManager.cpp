//インクルード=================================================
#include "MeshManager.h"

#include <utility>

#include "Engine/Graphics/Resources/BoxMesh.h"
#include "Engine/Graphics/Resources/IMesh.h"
#include "Engine/Graphics/Resources/StaticMesh.h"
#include "Engine/System/Debug/Logger.h"

// API
#include "Engine/API/ThreadPoolAPI.h"

using ResourceMesh = Graphics::Resources::IMesh;

namespace Graphics
{
    namespace Assets
    {
        namespace
        {
            /// <summary>
            /// 静的メッシュのキーを生成する。
            /// </summary>
            /// <param name="fileName">メッシュのファイル名</param>
            /// <param name="textureDirectory">テクスチャのディレクトリ</param>
            /// <param name="flip">座標系を左手系に変換するかどうか</param>
            /// <param name="gridDivisions">不透明地形の各軸の分割数。0の場合は分割しない</param>
            /// <returns>生成されたキー</returns>
            std::string MakeStaticMeshKey(const std::string& fileName, const std::string& textureDirectory, bool flip, unsigned int gridDivisions)
            {
                // 同じファイルでもテクスチャの場所や座標系変換の有無で内容が異なる。
                // ファイル名の長さを含め、パス中の区切り文字による衝突も防ぐ。
                return std::to_string(fileName.size()) + ":" + fileName + textureDirectory + (flip ? "@flip" : "@no_flip") + "@"
                       + std::to_string(gridDivisions);
            }
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        MeshManager::MeshManager() :
            m_id(0)
        {}

        /// <summary>
        /// 一時保持しているアセットを解放し、解放タスクの完了を待つ
        /// </summary>
        void MeshManager::OnDispose()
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
        /// メッシュをロードし、シーンの初期化完了まで一時保持する
        /// </summary>
        /// <param name="fileName">メッシュのファイルパス</param>
        /// <param name="textureDirectory">テクスチャのディレクトリパス</param>
        /// <param name="flip">座標系を左手系に変換するかどうか</param>
        /// <param name="gridDivisions">不透明地形の各軸の分割数。0の場合は分割しない</param>
        /// <returns>アセットを保持できた場合はtrue、失敗した場合はfalse</returns>
        bool MeshManager::LoadStaticMesh(const std::string& fileName, const std::string& textureDirectory, bool flip, unsigned int gridDivisions)
        {
            return m_preloadedAssets.Load(
                [&]()
                {
                    return FindOrLoadStaticMesh(fileName, textureDirectory, flip, gridDivisions);
                });
        }

        /// <summary>
        /// ロード済みのメッシュを取得する。取得後もReleasePreloadedAssetsを呼ぶまで一時保持を継続する。
        /// </summary>
        /// <param name="fileName">メッシュのファイルパス</param>
        /// <param name="textureDirectory">テクスチャのディレクトリパス</param>
        /// <param name="flip">座標系を左手系に変換するかどうか</param>
        /// <param name="gridDivisions">不透明地形の各軸の分割数。0の場合は分割しない</param>
        /// <returns>アセットの共有ポインタ。未登録または期限切れの場合はnullptr</returns>
        std::shared_ptr<const Mesh> MeshManager::GetStaticMesh(const std::string& fileName,
                                                               const std::string& textureDirectory,
                                                               bool flip,
                                                               unsigned int gridDivisions) const
        {
            const auto key = MakeStaticMeshKey(fileName, textureDirectory, flip, gridDivisions);
            return FindByKey(key);
        }

        /// <summary>
        /// 原点を中心とする一辺1のボックスメッシュを生成する
        /// </summary>
        /// <returns>
        /// <para>生成したメッシュのアセットのポインタ</para>
        /// <para>失敗したら nullptr を返す</para>
        /// </returns>
        std::shared_ptr<const Mesh> MeshManager::CreateBoxMesh()
        {
            using BoxMesh = Graphics::Resources::BoxMesh;

            static const std::string cacheKey = "@primitive:box";

            if (auto asset = FindByKey(cacheKey))
            {
                return asset;
            }

            // ボックスメッシュの生成
            std::unique_ptr<BoxMesh> mesh = std::make_unique<BoxMesh>(BoxMesh::PassKey());

            auto buildResult = mesh->Create();
            if (!buildResult)
            {
                return nullptr;
            }

            return RegisterMesh(std::move(mesh), cacheKey, std::move(*buildResult));
        }

        /// <summary>
        /// メッシュの解放依頼
        /// </summary>
        /// <param name="id">解放するメッシュのID</param>
        /// <param name="key">キャッシュの削除をするメッシュアセットのキー</param>
        void MeshManager::Release(Graphics::Resources::MeshID id, const std::string& key)
        {
            auto handle = API::ThreadPool().Enqueue(
                [this, id, key]()
                {
                    std::unique_lock<std::shared_mutex> lock(m_mtx);

                    m_container.RemoveMesh(id);

                    if (const auto it = m_meshAssets.find(key); it != m_meshAssets.end())
                    {
                        if (it->second.expired())
                        {
                            m_meshAssets.erase(it);
                        }
                    }
                });

            std::lock_guard<std::mutex> lock(m_releaseTasksMtx);
            m_releaseTasks.emplace_back(std::move(handle));
        }

        /// <summary>
        /// メッシュをバインドする
        /// </summary>
        /// <param name="asset">バインドするメッシュのアセット</param>
        void MeshManager::Bind(const std::shared_ptr<const Mesh>& asset) const
        {
            if (!asset)
            {
                System::Debug::Logger::ErrorToMessageBox("MeshManager::Bind - Invalid asset");
                return;
            }

            std::shared_lock lock(m_mtx);

            my::observer_ptr<const ResourceMesh> mesh = m_container.FindMesh(asset->GetId());
            if (mesh)
            {
                mesh->BindBuffer();
            }
        }

        /// <summary>
        /// キャッシュキーに対応するアセットを取得する内部関数
        /// </summary>
        /// <param name="cacheKey">アセットのキャッシュキー</param>
        /// <returns>アセットの共有ポインタ。未登録または期限切れの場合はnullptr</returns>
        std::shared_ptr<const Mesh> MeshManager::FindByKey(const std::string& cacheKey) const
        {
            std::shared_lock lock(m_mtx);
            const auto it = m_meshAssets.find(cacheKey);
            return it != m_meshAssets.end() ? it->second.lock() : nullptr;
        }

        /// <summary>
        /// メッシュのロードを行う内部関数。キャッシュ済みのメッシュがあればそれを返す。
        /// </summary>
        /// <param name="fileName">メッシュのファイルパス</param>
        /// <param name="textureDirectory">テクスチャのディレクトリパス</param>
        /// <param name="flip">座標系を左手系に変換するかどうか</param>
        /// <param name="gridDivisions">不透明地形の各軸の分割数。0の場合は分割しない</param>
        /// <returns>
        /// <para>ロードしたメッシュのアセットのポインタ</para>
        /// <para>失敗したら nullptr を返す</para>
        /// </returns>
        std::shared_ptr<const Mesh> MeshManager::FindOrLoadStaticMesh(const std::string& fileName,
                                                                      const std::string& textureDirectory,
                                                                      bool flip,
                                                                      unsigned int gridDivisions)
        {
            using StaticMesh = Graphics::Resources::StaticMesh;

            // 座標系変換や区画分割の異なるメッシュは別々に保持する。
            const std::string cacheKey = MakeStaticMeshKey(fileName, textureDirectory, flip, gridDivisions);

            if (auto asset = FindByKey(cacheKey))
            {
                return asset;
            }

            // メッシュのロード
            std::unique_ptr<StaticMesh> mesh = std::make_unique<StaticMesh>(StaticMesh::PassKey());

            auto buildResult = mesh->Load(fileName, textureDirectory, flip, gridDivisions);
            if (!buildResult)
            {
                return nullptr;
            }

            return RegisterMesh(std::move(mesh), cacheKey, std::move(*buildResult));
        }

        /// <summary>
        /// 生成またはロードしたメッシュをコンテナに格納し、アセットを登録する内部関数
        /// </summary>
        /// <param name="mesh">生成またはロードしたメッシュ</param>
        /// <param name="cacheKey">メッシュのキャッシュキー</param>
        /// <param name="buildResult">メッシュの構築結果</param>
        /// <returns>生成・ロード中に同じキーで登録されたアセットがあれば、そのアセットを返す</returns>
        std::shared_ptr<const Mesh> MeshManager::RegisterMesh(std::unique_ptr<ResourceMesh> mesh,
                                                              const std::string& cacheKey,
                                                              Graphics::Data::MeshBuildResult buildResult)
        {
            std::unique_lock<std::shared_mutex> lock(m_mtx);

            // ダブルチェック
            if (const auto it = m_meshAssets.find(cacheKey); it != m_meshAssets.end())
            {
                if (std::shared_ptr<const Mesh> asset = it->second.lock())
                {
                    return asset;
                }

                // 期限切れを即時クリーンアップ
                m_meshAssets.erase(it);
            }

            m_id++;  // 新しいIDを発行

            Mesh::Data data;
            data.id            = m_id;
            data.name          = cacheKey;
            data.nodes         = std::move(buildResult.nodes);
            data.rootNodeIndex = buildResult.rootNodeIndex;
            data.subsets       = std::move(buildResult.subsets);
            data.materials     = std::move(buildResult.materials);
            data.bounds        = std::move(buildResult.bounds);

            // コンテナに格納
            m_container.AddMesh(m_id, std::move(mesh));

            // アセットの作成
            std::shared_ptr<const Mesh> asset = std::make_shared<const Mesh>(Mesh::PassKey(), std::move(data), *this);
            m_meshAssets.emplace(cacheKey, asset);

            return asset;
        }
    }  // namespace Assets
}  // namespace Graphics
