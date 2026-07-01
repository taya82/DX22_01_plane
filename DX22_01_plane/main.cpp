//インクルード=================================================
#include "main.h"

#include "Application.h"

#include <PxPhysicsAPI.h>

// メンバ変数として保持する主要オブジェクト
physx::PxDefaultAllocator gAllocator;
physx::PxDefaultErrorCallback gErrorCallback;
physx::PxFoundation* gFoundation = nullptr;
physx::PxPhysics* gPhysics       = nullptr;
physx::PxScene* gScene           = nullptr;

bool InitializePhysX()
{
    // 1. Foundationの作成（すべての基盤）
    gFoundation = PxCreateFoundation(PX_PHYSICS_VERSION, gAllocator, gErrorCallback);
    if (!gFoundation)
    {
        return false;
    }

    // 2. Physicsオブジェクトの作成
    // ※ 最初のうちは、Pvd（PhysX Visual Debugger）などの接続設定はスキップしてシンプルに作ります
    gPhysics = PxCreatePhysics(PX_PHYSICS_VERSION, *gFoundation, physx::PxTolerancesScale(), true);
    if (!gPhysics)
    {
        return false;
    }

    // 3. シーン（物理空間）の作成設定
    physx::PxSceneDesc sceneDesc(gPhysics->getTolerancesScale());
    sceneDesc.gravity = physx::PxVec3(0.0f, -9.81f, 0.0f);  // 重力の設定

    // CPUシミュレーション用のDispatcherを作成（とりあえず1スレッドでOK）
    physx::PxDefaultCpuDispatcher* dispatcher = physx::PxDefaultCpuDispatcherCreate(1);
    sceneDesc.cpuDispatcher                   = dispatcher;
    sceneDesc.filterShader                    = physx::PxDefaultSimulationFilterShader;  // 標準の衝突判定シェーダー

    // シーンの作成
    gScene = gPhysics->createScene(sceneDesc);
    if (!gScene)
    {
        return false;
    }

    return true;
}

void ShutdownPhysX()
{
    // 作成した逆の順番で安全に破棄していく
    if (gScene)
    {
        gScene->release();
        gScene = nullptr;
    }
    if (gPhysics)
    {
        gPhysics->release();
        gPhysics = nullptr;
    }
    if (gFoundation)
    {
        gFoundation->release();
        gFoundation = nullptr;
    }
}

/// <summary>
/// エントリーポイント
/// </summary>
int main()
{
#if defined(DEBUG) || defined(_DEBUG)
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
#endif  //defined(DEBUG) || defined(_DEBUG)

    //FreeConsole();

    InitializePhysX();

    // アプリケーション実行
    Application app;
    app.Run(SCREEN_WIDTH, SCREEN_HEIGHT);

    ShutdownPhysX();

    return 0;
}