//インクルード=================================================
#include "DebugConfig.h"

#include "Engine/Game/Debug/GameProfiler.h"

/// <summary>
/// ゲーム固有のデバッグ項目を登録する
/// </summary>
void RegisterDebugItems()
{
#if defined(ENABLE_PROFILER)
    Game::Debug::GameProfiler::Register();
#endif
}