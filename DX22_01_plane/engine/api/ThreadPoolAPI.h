#pragma once

#include "Engine/System/Thread/ThreadPool.h"

namespace API
{
    /// <summary>
    /// スレッドプールにアクセスするAPI
    /// </summary>
    System::Thread::ThreadPool& ThreadPool();
}  // namespace API