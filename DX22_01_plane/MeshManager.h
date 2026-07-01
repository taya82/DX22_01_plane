#pragma once

#pragma once

#include <memory>
#include <my/observer_ptr.h>
#include <shared_mutex>
#include <unordered_map>
#include <vector>

#include "MeshContainer.h"
#include "MeshID.h"
#include "common/Singleton.h"
#include "system/TaskHandle.h"

namespace Graphics
{
    struct Subset;

    namespace Assets
    {
        class Material;
        class MeshAsset;

        /// <summary>
        /// <para>メッシュを管理するクラス</para>
        /// <para>メッシュの実データはコンテナに格納し、メッシュアセットの管理を行う</para>
        /// </summary>
        class MeshManager : public Common::Singleton<MeshManager>
        {
            friend class Common::Singleton<MeshManager>;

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
            std::vector<System::TaskHandle<void>> m_releaseTasks;
            std::mutex m_releaseTasksMtx;

        private:
            MeshManager();
            ~MeshManager() = default;

        public:
            void OnDispose();

            // メッシュをロード
            [[nodiscard]] std::shared_ptr<const MeshAsset> LoadStaticMesh(const std::string& fileName,
                                                                          const std::string& textureDirectory = "",
                                                                          bool flip                           = false);

            // メッシュの解放依頼
            void Release(Graphics::Resources::MeshID id, const std::string& key);

            void Bind(const std::shared_ptr<const MeshAsset>& asset) const;
        };
    }  // namespace Assets
}  // namespace Graphics