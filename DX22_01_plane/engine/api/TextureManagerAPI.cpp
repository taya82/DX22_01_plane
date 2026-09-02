//インクルード=================================================
#include "TextureManagerAPI.h"

#include "engine/Texture.h"

/// <summary>
/// テクスチャマネージャーにアクセスするAPI
/// </summary>
/// <returns>テクスチャマネージャーのインスタンスへの参照</returns>
Graphics::Assets::TextureManager& API::Texture()
{
    return Graphics::Assets::TextureManager::GetInstance();
}