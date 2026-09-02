//インクルード=================================================
#include "ShaderManagerAPI.h"

#include "engine/Shader.h"

/// <summary>
/// シェーダーマネージャーにアクセスするAPI
/// </summary>
/// <returns>シェーダーマネージャーのインスタンスへの参照</returns>
Graphics::Assets::ShaderManager& API::Shader()
{
    return Graphics::Assets::ShaderManager::GetInstance();
}