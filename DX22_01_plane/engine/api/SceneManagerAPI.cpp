//インクルード=================================================
#include "SceneManagerAPI.h"

/// <summary>
/// シーンマネージャーにアクセスするAPI
/// </summary>
/// <returns>シーンマネージャーのインスタンスへの参照</returns>
Game::Scene::SceneManager& API::Scene()
{
    return Game::Scene::SceneManager::GetInstance();
}