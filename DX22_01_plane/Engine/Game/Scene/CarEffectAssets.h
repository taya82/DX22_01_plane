#pragma once

#include <string>

#include "Engine/Game/Data/CarParticleEffects.h"
#include "Engine/Graphics/Assets/AssetLoader.h"
#include "Engine/Graphics/Assets/ShaderType.h"
#include "Engine/System/Debug/Logger.h"

namespace Game
{
    namespace Scene
    {
        /// <summary>
        /// タイトルと走行シーンで共有する車両エフェクトのアセット
        /// </summary>
        namespace CarEffectAssets
        {
            /// <summary>
            /// 車両の生成前に各エフェクトの描画設定から必要なアセットを読み込む。
            /// </summary>
            /// <param name="sceneName">読み込みを要求したシーンの名前</param>
            /// <param name="effects">事前に読み込むアセットを指定する車両エフェクト一式</param>
            /// <returns>エフェクトの設定が有効で、必要なアセットをすべて読み込めた場合はtrue</returns>
            [[nodiscard]] inline bool Preload(const std::string& sceneName, const Data::CarParticleEffects& effects = Data::GetCarParticleEffects())
            {
                using Graphics::Assets::ShaderType;
                const auto failed = [&sceneName](const std::string& path)
                {
                    System::Debug::Logger::Warn("Failed to preload required asset in ", sceneName, ": ", path);
                    return false;
                };

                if (!effects.IsValid())
                {
                    return false;
                }

                for (const auto& settings : effects.GetRenderSettings())
                {
                    if (!settings.texture.empty() && !Graphics::Assets::PreloadTexture(settings.texture))
                    {
                        return failed(settings.texture);
                    }
                    if (!Graphics::Assets::PreloadShader(ShaderType::Vertex, settings.vertexShader))
                    {
                        return failed(settings.vertexShader);
                    }
                    if (!Graphics::Assets::PreloadShader(ShaderType::Pixel, settings.pixelShader))
                    {
                        return failed(settings.pixelShader);
                    }
                }
                return true;
            }
        }  // namespace CarEffectAssets
    }  // namespace Scene
}  // namespace Game
