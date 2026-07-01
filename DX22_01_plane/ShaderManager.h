#pragma once

#include <memory>
#include <shared_mutex>
#include <unordered_map>

#include "ShaderContainer.h"
#include "ShaderID.h"
#include "common/Singleton.h"
#include "system/TaskHandle.h"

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

        private:
            using ShaderAssetCache = std::unordered_map<std::string, std::weak_ptr<const ShaderAsset>>;

        private:
            // テクスチャの実データを格納するコンテナ
            Graphics::Resources::ShaderContainer m_container;
            // アセットのキャッシュ
            ShaderAssetCache m_shaderAssets;

            Graphics::Resources::ShaderID m_id;

            mutable std::shared_mutex m_mtx;

            // 解放タスク管理
            std::vector<System::TaskHandle<void>> m_releaseTasks;
            std::mutex m_releaseTasksMtx;

        private:
            ShaderManager();
            ~ShaderManager() = default;

        private:
            // シェーダーのロード（共通処理）
            template<typename T>
            std::shared_ptr<const ShaderAsset> LoadShader(const std::string& filePath, const std::string& entryPoint)
            {
                // filePath と entryPoint を組み合わせたキーを使う
                const std::string cacheKey = filePath + "@" + entryPoint;

                {
                    std::shared_lock lock(m_mtx);

                    // キャッシュのチェック
                    if (const auto it = m_shaderAssets.find(cacheKey); it != m_shaderAssets.end())
                    {
                        if (std::shared_ptr<const ShaderAsset> asset = it->second.lock())
                        {
                            return asset;
                        }
                    }
                }

                std::unique_lock lock(m_mtx);

                // ダブルチェック
                if (const auto it = m_shaderAssets.find(cacheKey); it != m_shaderAssets.end())
                {
                    if (std::shared_ptr<const ShaderAsset> asset = it->second.lock())
                    {
                        return asset;
                    }

                    // 期限切れを即時クリーンアップ
                    m_shaderAssets.erase(it);
                }

                // シェーダーの生成
                std::unique_ptr<T> shader = std::make_unique<T>(typename T::PassKey());
                if (const bool result = shader->Create(filePath, entryPoint); result == false)
                {
                    return nullptr;
                }

                m_id++;  // 新しいIDを発行

                // コンテナに格納
                m_container.AddShader(m_id, std::move(shader));

                // アセットの生成
                std::shared_ptr<const ShaderAsset> asset =
                    std::make_shared<const ShaderAsset>(ShaderAsset::PassKey(), m_id, cacheKey, entryPoint, *this);
                m_shaderAssets.emplace(cacheKey, asset);

                return asset;
            }

        public:
            void OnDispose();

            // シェーダーのロード
            [[nodiscard]] std::shared_ptr<const ShaderAsset> Load(ShaderType type,
                                                                  const std::string& filePath,
                                                                  const std::string& entryPoint = "main");

            // シェーダーの解放依頼
            void Release(Graphics::Resources::ShaderID id, const std::string& key);

            void Bind(const std::shared_ptr<const ShaderAsset>& asset) const;
        };
    }  // namespace Assets
}  // namespace Graphics