#pragma once

#include <my/observer_ptr.h>
#include <string>

namespace Graphics
{
    namespace Assets
    {
        class MeshAsset;
        class TextureAsset;
        class ShaderAsset;
        enum class ShaderType;

        // メッシュロード
        [[nodiscard]] bool LoadStaticMesh(const std::string& fileName, const std::string& textureDirectory = "", bool flip = false);

        // テクスチャロード
        [[nodiscard]] std::shared_ptr<const TextureAsset> LoadTexture(const std::string& fileName);
        [[nodiscard]] std::shared_ptr<const TextureAsset> LoadTextureFromMemory(my::observer_ptr<const unsigned char> pData,
                                                                                int size,
                                                                                const std::string& cacheKey);
        [[nodiscard]] bool PreloadTexture(const std::string& fileName);
        [[nodiscard]] bool PreloadFromMemory(my::observer_ptr<const unsigned char> pData, int len, const std::string& cacheKey);

        // シェーダーロード
        [[nodiscard]] std::shared_ptr<const ShaderAsset> LoadShader(ShaderType type,
                                                                    const std::string& filePath,
                                                                    const std::string& entryPoint = "main");
        [[nodiscard]] bool PreloadShader(ShaderType type, const std::string& filePath, const std::string& entryPoint = "main");

        // メッシュ取得
        [[nodiscard]] std::shared_ptr<const MeshAsset> GetLoadedStaticMesh(const std::string& fileName,
                                                                           const std::string& textureDirectory = "",
                                                                           bool flip                           = false);
        [[nodiscard]] std::shared_ptr<const MeshAsset> GetBoxMesh();

        // テクスチャ取得
        [[nodiscard]] std::shared_ptr<const TextureAsset> GetLoadedTexture(const std::string& fileName);

        // シェーダー取得
        [[nodiscard]] std::shared_ptr<const ShaderAsset> GetLoadedShader(ShaderType type,
                                                                         const std::string& filePath,
                                                                         const std::string& entryPoint = "main");
    }  // namespace Assets
}  // namespace Graphics