//インクルード=================================================
#include "MeshManagerAPI.h"

#include "Engine/Graphics/Resources/IMesh.h"

/// <summary>
/// メッシュマネージャーにアクセスするAPI
/// </summary>
/// <returns>メッシュマネージャーのインスタンスへの参照</returns>
Graphics::Assets::MeshManager& API::Mesh()
{
    return Graphics::Assets::MeshManager::GetInstance();
}