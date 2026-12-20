//インクルード=================================================
#include "AudioManagerAPI.h"

/// <summary>
/// オーディオマネージャーにアクセスするAPI
/// </summary>
/// <returns>オーディオマネージャーのインスタンスへの参照</returns>
System::Audio::AudioManager& API::Audio()
{
    return System::Audio::AudioManager::GetInstance();
}