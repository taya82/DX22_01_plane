//インクルード=================================================
#include "ShaderManager.h"

#include "PixelShader.h"
#include "ShaderAsset.h"
#include "ShaderType.h"
#include "VertexShader.h"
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
        ShaderManager::ShaderManager() :
            m_id(0)
        {}

        /// <summary>
        /// 解放タスクの完了を待つ
        /// </summary>
        void ShaderManager::OnDispose()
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
        /// シェーダーオブジェクトの生成
        /// </summary>
        /// <param name="type">シェーダーの種類</param>
        /// <param name="filePath">シェーダーファイルのパス</param>
        /// <param name="entryPoint">シェーダーのエントリーポイント（デフォルトは"main"）</param>
        /// <returns>
        /// <para>生成されたシェーダーオブジェクトのアセットのポインタ</para>
        /// <para>生成に失敗したら nullptr を返す</para>
        /// </returns>
        std::shared_ptr<const ShaderAsset> ShaderManager::Load(ShaderType type,
                                                               const std::string& filePath,
                                                               const std::string& entryPoint)
        {
            switch (type)
            {
                case Graphics::Assets::ShaderType::Vertex:
                    return LoadShader<Graphics::Resources::VertexShader>(filePath, entryPoint);
                case Graphics::Assets::ShaderType::Pixel:
                    return LoadShader<Graphics::Resources::PixelShader>(filePath, entryPoint);
            }

            return nullptr;
        }

        /// <summary>
        /// シェーダーの解放依頼
        /// </summary>
        /// <param name="id">解放するシェーダーのID</param>
        /// <param name="key">キャッシュの削除をするシェーダーアセットのキー</param>
        void ShaderManager::Release(Graphics::Resources::ShaderID id, const std::string& key)
        {
            auto handle = API::ThreadPool().Enqueue(
                [this, id, key]()
                {
                    std::unique_lock<std::shared_mutex> lock(m_mtx);

                    m_container.RemoveShader(id);

                    if (const auto it = m_shaderAssets.find(key); it != m_shaderAssets.end())
                    {
                        if (it->second.expired())
                        {
                            m_shaderAssets.erase(it);
                        }
                    }
                });

            std::lock_guard<std::mutex> lock(m_releaseTasksMtx);
            m_releaseTasks.emplace_back(std::move(handle));
        }

        /// <summary>
        /// シェーダーをバインドする
        /// </summary>
        /// <param name="asset">バインドするシェーダーのアセット</param>
        void ShaderManager::Bind(const std::shared_ptr<const ShaderAsset>& asset) const
        {
            if (!asset)
            {
                System::Debug::DebugLogger::ErrorToMessageBox("ShaderManager::Bind - Invalid asset");
                return;
            }

            std::shared_lock lock(m_mtx);

            my::observer_ptr<const Graphics::Resources::Shader> shader = m_container.FindShader(asset->GetId());
            if (shader)
            {
                shader->Bind();
            }
        }
    }  // namespace Assets
}  // namespace Graphics