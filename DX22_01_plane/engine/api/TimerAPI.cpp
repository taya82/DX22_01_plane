//インクルード=================================================
#include "TimerAPI.h"

/// <summary>
/// ゲームタイマーにアクセスするAPI
/// </summary>
/// <returns>ゲームタイマーのインスタンスへの参照</returns>
Utility::Timer& API::Timer()
{
    return Utility::Timer::GetInstance();
}