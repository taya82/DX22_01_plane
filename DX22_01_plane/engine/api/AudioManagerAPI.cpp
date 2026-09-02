//インクルード=================================================
#include "AudioManagerAPI.h"

/// <summary>
/// オーディオマネージャーにアクセスするAPI
/// </summary>
/// <returns>オーディオマネージャーのインスタンスへの参照</returns>
System::AudioManager& API::Audio()
{
    return System::AudioManager::GetInstance();
}