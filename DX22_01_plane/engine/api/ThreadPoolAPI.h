#pragma once

#include "engine/system/Thread/ThreadPool.h"

namespace API
{
    /// <summary>
    /// スレッドプールにアクセスするAPI
    /// </summary>
    System::Thread::ThreadPool& ThreadPool();
}  // namespace API