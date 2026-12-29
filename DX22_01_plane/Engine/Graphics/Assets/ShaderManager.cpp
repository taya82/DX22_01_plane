//インクルード=================================================
#include "ShaderManager.h"

#include <utility>

#include "Engine/Graphics/Resources/PixelShader.h"
#include "Engine/Graphics/Resources/Shader.h"
#include "Engine/Graphics/Resources/VertexShader.h"
#include "Engine/System/Debug/Logger.h"
#include "ShaderType.h"

// API
#include "Engine/API/ThreadPoolAPI.h"

using ResourceShader = Graphics::Resources::Shader;

namespace Graphics
{
    namespace Assets
    {
        namespace
        {
            /// <summary>
            /// シェーダーのキャッシュキーを生成する
            /// </summary>
            /// <param name="type">シェーダーの種類</param>
            /// <param name="filePath">シェーダーファイルのパス</param>
            /// <param name="entryPoint">エントリーポイント</param>
            /// <returns></returns>
            std::string MakeShaderKey(ShaderType type, const std::string& filePath, const std::string& entryPoint)
            {
                // 種類・ファイルパス・エントリーポイントを組み合わせたキーを使う。
                return std::to_string(static_cast<int>(type)) + ":" + std::to_string(filePath.size()) + ":" + filePath + entryPoint;
            }
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        ShaderManager::ShaderManager() :
            m_id(0)
        {}

        /// <summary>
        /// 一時保持しているアセットを解放し、解放タスクの完了を待つ
        /// </summary>
        void ShaderManager::OnDispose()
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
        /// シェーダーオブジェクトの生成
        /// </summary>
        /// <param name="type">シェーダーの種類</param>
        /// <param name="filePath">シェーダーファイルのパス</param>
        /// <param name="entryPoint">シェーダーのエントリーポイント（デフォルトは"main"）</param>
        /// <returns>
        /// <para>生成されたシェーダーオブジェクトのアセットのポインタ</para>
        /// <para>生成に失敗したら nullptr を返す</para>
        /// </returns>
        std::shared_ptr<const Shader> ShaderManager::Load(ShaderType type, const std::string& filePath, const std::string& entryPoint)
        {
            const auto key = MakeShaderKey(type, filePath, entryPoint);
            switch (type)
            {
                case ShaderType::Vertex:
                    return LoadShader<Graphics::Resources::VertexShader>(key, filePath, entryPoint);
                case ShaderType::Pixel:
                    return LoadShader<Graphics::Resources::PixelShader>(key, filePath, entryPoint);
                default:
                    return nullptr;
            }
        }

        /// <summary>
        /// シェーダーオブジェクトを生成し、シーンの初期化完了まで一時保持する
        /// </summary>
        /// <param name="type">シェーダーの種類</param>
        /// <param name="filePath">シェーダーファイルのパス</param>
        /// <param name="entryPoint">シェーダーのエントリーポイント（デフォルトは"main"）</param>
        /// <returns>アセットを保持できた場合はtrue、失敗した場合はfalse</returns>
        bool ShaderManager::Preload(ShaderType type, const std::string& filePath, const std::string& entryPoint)
        {
            return m_preloadedAssets.Load(
                [&]()
                {
                    return Load(type, filePath, entryPoint);
                });
        }

        /// <summary>
        /// キャッシュからロード済みのシェーダーを取得する。
        /// </summary>
        /// <param name="type">シェーダーの種類</param>
        /// <param name="filePath">シェーダーファイルのパス</param>
        /// <param name="entryPoint">シェーダーのエントリーポイント（デフォルトは"main"）</param>
        /// <returns>アセットの共有ポインタ。未登録または期限切れの場合はnullptr</returns>
        std::shared_ptr<const Shader> ShaderManager::Get(ShaderType type, const std::string& filePath, const std::string& entryPoint) const
        {
            const auto key = MakeShaderKey(type, filePath, entryPoint);
            return FindByKey(key);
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
        void ShaderManager::Bind(const std::shared_ptr<const Shader>& asset) const
        {
            if (!asset)
            {
                System::Debug::Logger::ErrorToMessageBox("ShaderManager::Bind - Invalid asset");
                return;
            }

            std::shared_lock lock(m_mtx);

            my::observer_ptr<const ResourceShader> shader = m_container.FindShader(asset->GetId());
            if (shader)
            {
                shader->Bind();
            }
        }

        /// <summary>
        /// キャッシュキーに対応するアセットを取得する内部関数
        /// </summary>
        /// <param name="cacheKey">アセットのキャッシュキー</param>
        /// <returns>アセットの共有ポインタ。未登録または期限切れの場合はnullptr</returns>
        std::shared_ptr<const Shader> ShaderManager::FindByKey(const std::string& cacheKey) const
        {
            std::shared_lock lock(m_mtx);
            const auto it = m_shaderAssets.find(cacheKey);
            return it != m_shaderAssets.end() ? it->second.lock() : nullptr;
        }

        /// <summary>
        /// シェーダーをロードする内部関数
        /// </summary>
        template<typename T>
        std::shared_ptr<const Shader> ShaderManager::LoadShader(const std::string& cacheKey,
                                                                const std::string& filePath,
                                                                const std::string& entryPoint)
        {
            if (auto asset = FindByKey(cacheKey))
            {
                return asset;
            }

            // シェーダーの生成
            std::unique_ptr<T> shader = std::make_unique<T>(typename T::PassKey());
            if (const bool result = shader->Create(filePath, entryPoint); result == false)
            {
                return nullptr;
            }

            Shader::Data data;
            data.entryPoint = entryPoint;

            return RegisterShader(std::move(shader), cacheKey, std::move(data));
        }

        /// <summary>
        /// 生成したシェーダーをコンテナに格納し、アセットを登録する内部関数
        /// </summary>
        /// <param name="shader">生成したシェーダー</param>
        /// <param name="cacheKey">シェーダーのキャッシュキー</param>
        /// <param name="data">シェーダーアセット用のデータ</param>
        /// <returns>生成中に同じキーで登録されたアセットがあれば、そのアセットを返す</returns>
        std::shared_ptr<const Shader> ShaderManager::RegisterShader(std::unique_ptr<ResourceShader> shader,
                                                                    const std::string& cacheKey,
                                                                    Shader::Data data)
        {
            std::unique_lock<std::shared_mutex> lock(m_mtx);

            // ダブルチェック
            if (const auto it = m_shaderAssets.find(cacheKey); it != m_shaderAssets.end())
            {
                if (std::shared_ptr<const Shader> asset = it->second.lock())
                {
                    return asset;
                }

                // 期限切れを即時クリーンアップ
                m_shaderAssets.erase(it);
            }

            m_id++;  // 新しいIDを発行
            data.id   = m_id;
            data.name = cacheKey;

            // コンテナに格納
            m_container.AddShader(m_id, std::move(shader));

            // アセットの作成
            std::shared_ptr<const Shader> asset = std::make_shared<const Shader>(Shader::PassKey(), std::move(data), *this);
            m_shaderAssets.emplace(cacheKey, asset);

            return asset;
        }
    }  // namespace Assets
}  // namespace Graphics
