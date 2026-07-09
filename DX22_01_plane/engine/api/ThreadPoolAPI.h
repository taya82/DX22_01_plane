#pragma once

#include "engine/system/ThreadPool.h"

namespace API
{
    /// <summary>
    /// スレッドプールにアクセスするAPI
    /// </summary>
    System::ThreadPool& ThreadPool();
}  // namespace API