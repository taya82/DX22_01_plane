#pragma once

#include <string>

#include "Engine/Game/Object/UIObject.h"
#include "Engine/Graphics/Assets/AssetLoader.h"
#include "Engine/Graphics/Assets/ShaderType.h"

namespace Game
{
    namespace Scene
    {
        /// <summary>
        /// 複数のシーンで使用するUIのアセット
        /// </summary>
        namespace UIAssets
        {
            inline const std::string VS_UNLIT          = "Assets/Shader/VS/VS_UnlitTexture.hlsl";
            inline const std::string PS_UNLIT          = "Assets/Shader/PS/PS_UnlitTexture.hlsl";
            inline const std::string COUNTDOWN_TEXTURE = "Assets/Sprite/CountdownText.png";
            inline const std::string GO_TEXTURE        = "Assets/Sprite/GOText.png";

            /// <summary>
            /// シーンで事前に読み込んだシェーダーをUIの全スプライトに設定する
            /// </summary>
            /// <param name="ui">設定先のUI</param>
            inline void SetShaders(Object::UIObject& ui)
            {
                using Graphics::Assets::ShaderType;
                ui.SetShaders(Graphics::Assets::GetLoadedShader(ShaderType::Vertex, VS_UNLIT),
                              Graphics::Assets::GetLoadedShader(ShaderType::Pixel, PS_UNLIT));
            }
        }  // namespace UIAssets
    }  // namespace Scene
}  // namespace Game
