//インクルード=================================================
#include "AssetLoader.h"

// API
#include "Engine/API/MeshManagerAPI.h"
#include "Engine/API/ShaderManagerAPI.h"
#include "Engine/API/TextureManagerAPI.h"

namespace Graphics
{
    namespace Assets
    {
        /// <summary>
        /// 静的メッシュを読み込み、非同期ロードの後処理まで一時保持する。
        /// </summary>
        /// <param name="fileName">モデルファイルのパス</param>
        /// <param name="textureDirectory">モデルが参照するテクスチャのディレクトリ</param>
        /// <param name="flip">左手座標系に変換するかどうか</param>
        /// <param name="gridDivisions">不透明地形の各軸の分割数。0の場合は分割しない</param>
        /// <returns>アセットを一時保持できた場合は true、失敗した場合は false</returns>
        bool LoadStaticMesh(const std::string& fileName, const std::string& textureDirectory, bool flip, unsigned int gridDivisions)
        {
            return API::Mesh().LoadStaticMesh(fileName, textureDirectory, flip, gridDivisions);
        }

        /// <summary>
        /// テクスチャを読み込む。ロード済みならキャッシュを再利用する。
        /// </summary>
        /// <param name="fileName">テクスチャファイルのパス</param>
        /// <returns>テクスチャの共有ポインタ。読み込み失敗時は nullptr</returns>
        std::shared_ptr<const Texture> LoadTexture(const std::string& fileName)
        {
            return API::Texture().Load(fileName);
        }

        /// <summary>
        /// メモリからテクスチャを読み込む。ロード済みならキャッシュを再利用する。
        /// </summary>
        /// <param name="pData">テクスチャデータ</param>
        /// <param name="size">データのサイズ</param>
        /// <param name="cacheKey">キャッシュキー</param>
        /// <returns>テクスチャの共有ポインタ。読み込み失敗時は nullptr</returns>
        std::shared_ptr<const Texture> LoadTextureFromMemory(my::observer_ptr<const unsigned char> pData, int size, const std::string& cacheKey)
        {
            return API::Texture().LoadFromMemory(pData, size, cacheKey);
        }

        /// <summary>
        /// テクスチャを先読みし、非同期ロードの後処理まで一時保持する。
        /// </summary>
        /// <param name="fileName">テクスチャファイルのパス</param>
        /// <returns>アセットを一時保持できた場合は true、失敗した場合は false</returns>
        bool PreloadTexture(const std::string& fileName)
        {
            return API::Texture().Preload(fileName);
        }

        /// <summary>
        /// メモリからテクスチャを先読みし、非同期ロードの後処理まで一時保持する。
        /// </summary>
        /// <param name="pData">テクスチャデータ</param>
        /// <param name="len">データのサイズ</param>
        /// <param name="cacheKey">キャッシュキー</param>
        /// <returns>アセットを一時保持できた場合は true、失敗した場合は false</returns>
        bool PreloadFromMemory(my::observer_ptr<const unsigned char> pData, int len, const std::string& cacheKey)
        {
            return API::Texture().PreloadFromMemory(pData, len, cacheKey);
        }

        /// <summary>
        /// 指定した種類とエントリーポイントのシェーダーを読み込む。ロード済みならキャッシュを再利用する。
        /// </summary>
        /// <param name="type">シェーダーの種類</param>
        /// <param name="filePath">シェーダーファイルのパス</param>
        /// <param name="entryPoint">エントリーポイントの関数名</param>
        /// <returns>シェーダーの共有ポインタ。読み込み失敗時は nullptr</returns>
        std::shared_ptr<const Shader> LoadShader(ShaderType type, const std::string& filePath, const std::string& entryPoint)
        {
            return API::Shader().Load(type, filePath, entryPoint);
        }

        /// <summary>
        /// シェーダーを先読みし、非同期ロードの後処理まで一時保持する。
        /// </summary>
        /// <param name="type">シェーダーの種類</param>
        /// <param name="filePath">シェーダーファイルのパス</param>
        /// <param name="entryPoint">エントリーポイントの関数名</param>
        /// <returns>アセットを一時保持できた場合は true、失敗した場合は false</returns>
        bool PreloadShader(ShaderType type, const std::string& filePath, const std::string& entryPoint)
        {
            return API::Shader().Preload(type, filePath, entryPoint);
        }

        /// <summary>
        /// 読み込み時と同じ条件で、ロード済みの静的メッシュを取得する。
        /// </summary>
        /// <param name="fileName">モデルファイルのパス</param>
        /// <param name="textureDirectory">モデルが参照するテクスチャのディレクトリ</param>
        /// <param name="flip">左手座標系に変換するかどうか</param>
        /// <param name="gridDivisions">不透明地形の各軸の分割数。0の場合は分割しない</param>
        /// <returns>メッシュの共有ポインタ。キャッシュに有効なアセットがなければ nullptr</returns>
        std::shared_ptr<const Mesh> GetLoadedStaticMesh(const std::string& fileName,
                                                        const std::string& textureDirectory,
                                                        bool flip,
                                                        unsigned int gridDivisions)
        {
            return API::Mesh().GetStaticMesh(fileName, textureDirectory, flip, gridDivisions);
        }

        /// <summary>
        /// 原点を中心とする一辺1の立方体メッシュを取得する。キャッシュになければ生成する。
        /// </summary>
        /// <returns>立方体メッシュの共有ポインタ。生成失敗時は nullptr</returns>
        std::shared_ptr<const Mesh> GetBoxMesh()
        {
            return API::Mesh().CreateBoxMesh();
        }

        /// <summary>
        /// 指定したパスのロード済みテクスチャを取得する。
        /// </summary>
        /// <param name="fileName">テクスチャファイルのパス</param>
        /// <returns>テクスチャの共有ポインタ。キャッシュに有効なアセットがなければ nullptr</returns>
        std::shared_ptr<const Texture> GetLoadedTexture(const std::string& fileName)
        {
            return API::Texture().Get(fileName);
        }

        /// <summary>
        /// パス、種類、エントリーポイントが一致するロード済みシェーダーを取得する。
        /// </summary>
        /// <param name="type">シェーダーの種類</param>
        /// <param name="filePath">シェーダーファイルのパス</param>
        /// <param name="entryPoint">エントリーポイントの関数名</param>
        /// <returns>シェーダーの共有ポインタ。キャッシュに有効なアセットがなければ nullptr</returns>
        std::shared_ptr<const Shader> GetLoadedShader(ShaderType type, const std::string& filePath, const std::string& entryPoint)
        {
            return API::Shader().Get(type, filePath, entryPoint);
        }
    }  // namespace Assets
}  // namespace Graphics