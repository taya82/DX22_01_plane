//インクルード=================================================
#include "ThreadPoolAPI.h"

/// <summary>
/// スレッドプールにアクセスするAPI
/// </summary>
/// <returns>スレッドプールのインスタンスへの参照</returns>
System::ThreadPool& API::ThreadPool()
{
    return System::ThreadPool::GetInstance();
}