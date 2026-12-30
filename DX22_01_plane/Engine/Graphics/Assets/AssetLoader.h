#pragma once

#include <my/observer_ptr.h>
#include <string>

namespace Graphics
{
    namespace Assets
    {
        class Mesh;
        class Texture;
        class Shader;
        enum class ShaderType;

        // メッシュロード
        [[nodiscard]] bool LoadStaticMesh(const std::string& fileName,
                                          const std::string& textureDirectory = "",
                                          bool flip                           = false,
                                          unsigned int gridDivisions          = 0);

        // テクスチャロード
        [[nodiscard]] std::shared_ptr<const Texture> LoadTexture(const std::string& fileName);
        [[nodiscard]] std::shared_ptr<const Texture> LoadTextureFromMemory(my::observer_ptr<const unsigned char> pData,
                                                                           int size,
                                                                           const std::string& cacheKey);
        [[nodiscard]] bool PreloadTexture(const std::string& fileName);
        [[nodiscard]] bool PreloadFromMemory(my::observer_ptr<const unsigned char> pData, int len, const std::string& cacheKey);

        // シェーダーロード
        [[nodiscard]] std::shared_ptr<const Shader> LoadShader(ShaderType type,
                                                               const std::string& filePath,
                                                               const std::string& entryPoint = "main");
        [[nodiscard]] bool PreloadShader(ShaderType type, const std::string& filePath, const std::string& entryPoint = "main");

        // メッシュ取得
        [[nodiscard]] std::shared_ptr<const Mesh> GetLoadedStaticMesh(const std::string& fileName,
                                                                      const std::string& textureDirectory = "",
                                                                      bool flip                           = false,
                                                                      unsigned int gridDivisions          = 0);
        [[nodiscard]] std::shared_ptr<const Mesh> GetBoxMesh();

        // テクスチャ取得
        [[nodiscard]] std::shared_ptr<const Texture> GetLoadedTexture(const std::string& fileName);

        // シェーダー取得
        [[nodiscard]] std::shared_ptr<const Shader> GetLoadedShader(ShaderType type,
                                                                    const std::string& filePath,
                                                                    const std::string& entryPoint = "main");
    }  // namespace Assets
}  // namespace Graphics