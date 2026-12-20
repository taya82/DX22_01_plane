//インクルード=================================================
#include "ThreadPoolAPI.h"

/// <summary>
/// スレッドプールにアクセスするAPI
/// </summary>
/// <returns>スレッドプールのインスタンスへの参照</returns>
System::Thread::ThreadPool& API::ThreadPool()
{
    return System::Thread::ThreadPool::GetInstance();
}