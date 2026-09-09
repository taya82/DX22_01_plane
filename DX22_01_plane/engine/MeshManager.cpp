//インクルード=================================================
#include "MeshManager.h"

#include "BoxMesh.h"
#include "IMesh.h"
#include "MeshAsset.h"
#include "ModelNode.h"
#include "StaticMesh.h"
#include "Subset.h"
#include "game/math/Bounds.h"
#include "system/debug/DebugLogger.h"

// API
#include "api/ThreadPoolAPI.h"

namespace Graphics
{
    namespace Assets
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        MeshManager::MeshManager() :
            m_id(0)
        {}

        /// <summary>
        /// 解放タスクの完了を待つ
        /// </summary>
        void MeshManager::OnDispose()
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
        /// メッシュのロード
        /// </summary>
        /// <param name="fileName">メッシュのファイルパス</param>
        /// <param name="textureDirectory">テクスチャのディレクトリパス</param>
        /// <param name="flip">座標系を左手系に変換するかどうか</param>
        /// <returns>
        /// <para>ロードしたメッシュのアセットのポインタ</para>
        /// <para>失敗したら nullptr を返す</para>
        /// </returns>
        std::shared_ptr<const MeshAsset> MeshManager::LoadStaticMesh(const std::string& fileName,
                                                                     const std::string& textureDirectory,
                                                                     bool flip)
        {
            using StaticMesh = Graphics::Resources::StaticMesh;

            // 同じファイルでも座標系変換の有無で内容が異なるため、flipもキャッシュキーへ含める。
            const std::string cacheKey = fileName + "@" + textureDirectory + (flip ? "@flip" : "@no_flip");

            {
                std::shared_lock<std::shared_mutex> lock(m_mtx);

                // キャッシュのチェック
                if (const auto it = m_meshAssets.find(cacheKey); it != m_meshAssets.end())
                {
                    if (std::shared_ptr<const MeshAsset> asset = it->second.lock())
                    {
                        return asset;
                    }
                }
            }

            std::unique_lock<std::shared_mutex> lock(m_mtx);

            // ダブルチェック
            if (const auto it = m_meshAssets.find(cacheKey); it != m_meshAssets.end())
            {
                if (std::shared_ptr<const MeshAsset> asset = it->second.lock())
                {
                    return asset;
                }

                // 期限切れを即時クリーンアップ
                m_meshAssets.erase(it);
            }

            // メッシュアセット用のデータを格納する変数
            std::vector<Graphics::Data::ModelNode> nodes;
            std::size_t rootNodeIndex = Graphics::Data::INVALID_NODE_INDEX;
            std::vector<Graphics::Data::Subset> subsets;
            std::vector<std::shared_ptr<const Assets::Material>> materials;
            Game::Math::Bounds bounds;

            // メッシュのロード
            std::unique_ptr<StaticMesh> mesh = std::make_unique<StaticMesh>(StaticMesh::PassKey());
            if (const bool result =
                    mesh->Load(fileName, textureDirectory, flip, nodes, rootNodeIndex, subsets, materials, bounds);
                result == false)
            {
                return nullptr;
            }

            m_id++;  // 新しいIDを発行

            // コンテナに格納
            m_container.AddMesh(m_id, std::move(mesh));

            // アセットの作成
            std::shared_ptr<const MeshAsset> asset = std::make_shared<const MeshAsset>(MeshAsset::PassKey(),
                                                                                       m_id,
                                                                                       cacheKey,
                                                                                       std::move(nodes),
                                                                                       rootNodeIndex,
                                                                                       std::move(subsets),
                                                                                       std::move(materials),
                                                                                       std::move(bounds),
                                                                                       *this);
            m_meshAssets.emplace(cacheKey, asset);

            return asset;
        }

        /// <summary>
        /// 原点を中心とする一辺1のボックスメッシュを生成する
        /// </summary>
        /// <returns>
        /// <para>生成したメッシュのアセットのポインタ</para>
        /// <para>失敗したら nullptr を返す</para>
        /// </returns>
        std::shared_ptr<const MeshAsset> MeshManager::CreateBoxMesh()
        {
            using BoxMesh = Graphics::Resources::BoxMesh;

            static const std::string cacheKey = "@primitive:box";

            {
                std::shared_lock<std::shared_mutex> lock(m_mtx);

                if (const auto it = m_meshAssets.find(cacheKey); it != m_meshAssets.end())
                {
                    if (std::shared_ptr<const MeshAsset> asset = it->second.lock())
                    {
                        return asset;
                    }
                }
            }

            std::unique_lock<std::shared_mutex> lock(m_mtx);

            // ダブルチェック
            if (const auto it = m_meshAssets.find(cacheKey); it != m_meshAssets.end())
            {
                if (std::shared_ptr<const MeshAsset> asset = it->second.lock())
                {
                    return asset;
                }

                m_meshAssets.erase(it);
            }

            std::vector<Graphics::Data::ModelNode> nodes;
            std::size_t rootNodeIndex = Graphics::Data::INVALID_NODE_INDEX;
            std::vector<Graphics::Data::Subset> subsets;
            std::vector<std::shared_ptr<const Assets::Material>> materials;
            Game::Math::Bounds bounds;

            std::unique_ptr<BoxMesh> mesh = std::make_unique<BoxMesh>(BoxMesh::PassKey());
            if (const bool result = mesh->Create(nodes, rootNodeIndex, subsets, materials, bounds); result == false)
            {
                return nullptr;
            }

            m_id++;
            m_container.AddMesh(m_id, std::move(mesh));

            std::shared_ptr<const MeshAsset> asset = std::make_shared<const MeshAsset>(MeshAsset::PassKey(),
                                                                                       m_id,
                                                                                       cacheKey,
                                                                                       std::move(nodes),
                                                                                       rootNodeIndex,
                                                                                       std::move(subsets),
                                                                                       std::move(materials),
                                                                                       std::move(bounds),
                                                                                       *this);
            m_meshAssets.emplace(cacheKey, asset);

            return asset;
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
        void MeshManager::Bind(const std::shared_ptr<const MeshAsset>& asset) const
        {
            if (!asset)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("MeshManager::Bind - Invalid asset");
                return;
            }

            std::shared_lock<std::shared_mutex> lock(m_mtx);

            my::observer_ptr<const Graphics::Resources::IMesh> mesh = m_container.FindMesh(asset->GetId());
            if (mesh)
            {
                mesh->BindBuffer();
            }
        }
    }  // namespace Assets
}  // namespace Graphics
