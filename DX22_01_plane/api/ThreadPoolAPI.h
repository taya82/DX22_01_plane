#pragma once

#include "system/ThreadPool.h"

namespace API
{
    /// <summary>
    /// スレッドプールにアクセスするAPI
    /// </summary>
    System::ThreadPool& ThreadPool();
}