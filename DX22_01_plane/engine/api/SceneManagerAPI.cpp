//インクルード=================================================
#include "SceneManagerAPI.h"

/// <summary>
/// シーンマネージャーにアクセスするAPI
/// </summary>
/// <returns>シーンマネージャーのインスタンスへの参照</returns>
System::Scene::SceneManager& API::Scene()
{
    return System::Scene::SceneManager::GetInstance();
}