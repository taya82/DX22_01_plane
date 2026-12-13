#pragma once

#include <memory>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "Engine/Common/AssetPreloadStore.h"
#include "Engine/Common/Singleton.h"
#include "Engine/Graphics/Resources/ShaderContainer.h"
#include "Engine/Graphics/Resources/ShaderID.h"
#include "Engine/System/Thread/TaskHandle.h"

namespace Graphics
{
    namespace Assets
    {
        class ShaderAsset;

        enum class ShaderType;

        /// <summary>
        /// <para>シェーダーを管理するクラス</para>
        /// <para>シェーダーの実データはコンテナに格納し、シェーダーアセットの管理を行う</para>
        /// </summary>
        class ShaderManager : public Common::Singleton<ShaderManager>
        {
            friend class Common::Singleton<ShaderManager>;

        public:
            void OnDispose();

            // シェーダーをロードし、呼び出し元に共有ポインタを返す。
            [[nodiscard]] std::shared_ptr<const ShaderAsset> Load(ShaderType type,
                                                                  const std::string& filePath,
                                                                  const std::string& entryPoint = "main");

            // シーンの初期化完了まで、ロードしたシェーダーを一時保持する。
            [[nodiscard]] bool Preload(ShaderType type, const std::string& filePath, const std::string& entryPoint = "main");

            // 同じ種類・ファイルパス・エントリーポイントでロード済みシェーダーを取得する
            [[nodiscard]] std::shared_ptr<const ShaderAsset> Get(ShaderType type,
                                                                 const std::string& filePath,
                                                                 const std::string& entryPoint = "main") const;

            // シェーダーの解放依頼
            void Release(Graphics::Resources::ShaderID id, const std::string& key);

            void Bind(const std::shared_ptr<const ShaderAsset>& asset) const;

            /// <summary>
            /// シーンの初期化完了後に、事前ロードしたアセットの一時保持を解除する。
            /// </summary>
            /// <remarks>ロード失敗・キャンセル時は、ロードタスクの終了後に呼ぶ。</remarks>
            void ReleasePreloadedAssets()
            {
                m_preloadedAssets.Clear();
            }

        private:
            using ShaderAssetCache = std::unordered_map<std::string, std::weak_ptr<const ShaderAsset>>;

        private:
            // シェーダーの実データを格納するコンテナ
            Graphics::Resources::ShaderContainer m_container;

            // アセットのキャッシュ
            ShaderAssetCache m_shaderAssets;

            Graphics::Resources::ShaderID m_id;

            mutable std::shared_mutex m_mtx;

            // 解放タスク管理
            std::vector<System::Thread::TaskHandle<void>> m_releaseTasks;
            std::mutex m_releaseTasksMtx;

            // シーンの初期化が完了するまで、アセットを強参照で一時保持する。
            Common::AssetPreloadStore<ShaderAsset> m_preloadedAssets;

        private:
            ShaderManager();
            ~ShaderManager() = default;

        private:
            // シェーダーのロード（共通処理）
            template<typename T>
            std::shared_ptr<const ShaderAsset> LoadShader(const std::string& cacheKey, const std::string& filePath, const std::string& entryPoint);
        };
    }  // namespace Assets
}  // namespace Graphics
