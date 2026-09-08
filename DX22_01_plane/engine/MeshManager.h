#pragma once

#include <memory>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "MeshContainer.h"
#include "MeshID.h"
#include "common/Singleton.h"
#include "system/Thread/TaskHandle.h"

namespace Graphics
{
    namespace Assets
    {
        class MeshAsset;

        /// <summary>
        /// <para>メッシュを管理するクラス</para>
        /// <para>メッシュの実データはコンテナに格納し、メッシュアセットの管理を行う</para>
        /// </summary>
        class MeshManager : public Common::Singleton<MeshManager>
        {
            friend class Common::Singleton<MeshManager>;

        public:
            void OnDispose();

            // メッシュをロード
            [[nodiscard]] std::shared_ptr<const MeshAsset> LoadStaticMesh(const std::string& fileName,
                                                                          const std::string& textureDirectory = "",
                                                                          bool flip                           = false);

            // 一辺1のボックスメッシュを生成
            [[nodiscard]] std::shared_ptr<const MeshAsset> CreateBoxMesh();

            // メッシュの解放依頼
            void Release(Graphics::Resources::MeshID id, const std::string& key);

            void Bind(const std::shared_ptr<const MeshAsset>& asset) const;

        private:
            using MeshAssetCache = std::unordered_map<std::string, std::weak_ptr<const MeshAsset>>;

        private:
            // メッシュの実データを格納するコンテナ
            Graphics::Resources::MeshContainer m_container;
            // アセットのキャッシュ
            MeshAssetCache m_meshAssets;

            Graphics::Resources::MeshID m_id;

            mutable std::shared_mutex m_mtx;

            // 解放タスク管理
            std::vector<System::Thread::TaskHandle<void>> m_releaseTasks;
            std::mutex m_releaseTasksMtx;

        private:
            MeshManager();
            ~MeshManager() = default;
        };
    }  // namespace Assets
}  // namespace Graphics
