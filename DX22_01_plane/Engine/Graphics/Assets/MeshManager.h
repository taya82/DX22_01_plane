#pragma once

#include <memory>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "Engine/Common/AssetPreloadStore.h"
#include "Engine/Common/Singleton.h"
#include "Engine/Graphics/Data/MeshBuildResult.h"
#include "Engine/Graphics/Resources/MeshContainer.h"
#include "Engine/Graphics/Resources/MeshID.h"
#include "Engine/System/Thread/TaskHandle.h"
#include "Mesh.h"

namespace Graphics
{
    namespace Assets
    {
        /// <summary>
        /// <para>メッシュを管理するクラス</para>
        /// <para>メッシュの実データはコンテナに格納し、メッシュアセットの管理を行う</para>
        /// </summary>
        class MeshManager : public Common::Singleton<MeshManager>
        {
            friend class Common::Singleton<MeshManager>;

        public:
            void OnDispose();

            // メッシュをロードし、シーンの初期化完了まで一時保持する
            [[nodiscard]] bool LoadStaticMesh(const std::string& fileName,
                                              const std::string& textureDirectory = "",
                                              bool flip                           = false,
                                              unsigned int gridDivisions          = 0);

            // ロード済みメッシュを取得する。未登録または期限切れならnullptr。
            [[nodiscard]] std::shared_ptr<const Mesh> GetStaticMesh(const std::string& fileName,
                                                                    const std::string& textureDirectory = "",
                                                                    bool flip                           = false,
                                                                    unsigned int gridDivisions          = 0) const;

            // 一辺1のボックスメッシュを生成
            [[nodiscard]] std::shared_ptr<const Mesh> CreateBoxMesh();

            // メッシュの解放依頼
            void Release(Graphics::Resources::MeshID id, const std::string& key);

            void Bind(const std::shared_ptr<const Mesh>& asset) const;

            /// <summary>
            /// シーンの初期化完了後に、事前ロードしたアセットの一時保持を解除する。
            /// </summary>
            /// <remarks>ロード失敗・キャンセル時は、ロードタスクの終了後に呼ぶ。</remarks>
            void ReleasePreloadedAssets()
            {
                m_preloadedAssets.Clear();
            }

        private:
            using MeshCache = std::unordered_map<std::string, std::weak_ptr<const Mesh>>;

        private:
            // メッシュの実データを格納するコンテナ
            Graphics::Resources::MeshContainer m_container;

            // アセットのキャッシュ
            MeshCache m_meshAssets;

            Graphics::Resources::MeshID m_id;

            mutable std::shared_mutex m_mtx;

            // 解放タスク管理
            std::vector<System::Thread::TaskHandle<void>> m_releaseTasks;
            std::mutex m_releaseTasksMtx;

            // シーンの初期化が完了するまで、アセットを強参照で一時保持する。
            Common::AssetPreloadStore<Mesh> m_preloadedAssets;

        private:
            MeshManager();
            ~MeshManager() = default;

            [[nodiscard]] std::shared_ptr<const Mesh> FindByKey(const std::string& cacheKey) const;

            [[nodiscard]] std::shared_ptr<const Mesh> FindOrLoadStaticMesh(const std::string& fileName,
                                                                           const std::string& textureDirectory,
                                                                           bool flip,
                                                                           unsigned int gridDivisions);

            [[nodiscard]] std::shared_ptr<const Mesh> RegisterMesh(std::unique_ptr<Graphics::Resources::IMesh> mesh,
                                                                   const std::string& cacheKey,
                                                                   Graphics::Data::MeshBuildResult buildResult);
        };
    }  // namespace Assets
}  // namespace Graphics
