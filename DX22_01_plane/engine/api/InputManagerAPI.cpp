//インクルード=================================================
#include "InputManagerAPI.h"

/// <summary>
/// インプットマネージャーにアクセスするAPI
/// </summary>
/// <returns>インプットマネージャーのインスタンスへの参照</returns>
System::Input::InputManager& API::Input()
{
    return System::Input::InputManager::GetInstance();
}