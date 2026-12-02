#pragma once

#include <memory>
#include <mutex>
#include <shared_mutex>
#include <unordered_set>
#include <utility>

namespace Graphics
{
    namespace Assets
    {
        /// <summary>
        /// シーンの初期化が完了するまで、事前ロードしたアセットの強参照を保持する。キー検索は各マネージャーのキャッシュが担当する。
        /// </summary>
        template<typename Asset>
        class AssetPreloadStore
        {
        public:
            /// <summary>
            /// アセットを取得し、同じアセットは一度だけ保持する。
            /// </summary>
            template<typename Loader>
            [[nodiscard]] bool Load(Loader&& loader)
            {
                // 読み込み中も他のLoadは並行できる。ClearとDisposeは処理中のLoadが終わるまで待つ。
                std::shared_lock loadLock(m_loadMutex);
                if (m_disposed)
                {
                    return false;
                }

                auto asset = std::forward<Loader>(loader)();
                if (!asset)
                {
                    return false;
                }

                std::lock_guard assetsLock(m_assetsMutex);
                m_assets.insert(std::move(asset));
                return true;
            }

            /// <summary>
            /// 事前ロードで保持した強参照を解除する。次のロードでも再利用できる。
            /// </summary>
            void Clear()
            {
                std::unique_lock lock(m_loadMutex);
                m_assets.clear();
            }

            /// <summary>
            /// 全ての一時参照を解除し、以降の要求を受け付けない。
            /// </summary>
            void Dispose()
            {
                std::unique_lock lock(m_loadMutex);
                m_disposed = true;
                m_assets.clear();
            }

        private:
            std::shared_mutex m_loadMutex;
            std::mutex m_assetsMutex;
            std::unordered_set<std::shared_ptr<const Asset>> m_assets;
            bool m_disposed = false;
        };
    }  // namespace Assets
}  // namespace Graphics
