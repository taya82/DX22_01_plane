//インクルード=================================================
#include "InputManagerAPI.h"

/// <summary>
/// インプットマネージャーにアクセスするAPI
/// </summary>
/// <returns>インプットマネージャーのインスタンスへの参照</returns>
System::InputManager& API::Input()
{
    return System::InputManager::GetInstance();
}