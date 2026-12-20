//インクルード=================================================
#include "SingletonLocator.h"

#include <thread>

// API
#include "Engine/API/AudioManagerAPI.h"
#include "Engine/API/InputManagerAPI.h"
#include "Engine/API/MeshManagerAPI.h"
#include "Engine/API/PhysicsManagerAPI.h"
#include "Engine/API/SceneManagerAPI.h"
#include "Engine/API/ShaderManagerAPI.h"
#include "Engine/API/TextureManagerAPI.h"
#include "Engine/API/ThreadPoolAPI.h"
#include "Engine/API/TimerAPI.h"

namespace Common
{
    /// <summary>
    /// シングルトンを有効化する
    /// </summary>
    void AwakeAllSingletons()
    {
        // 登録の順番は依存関係を考慮して決める必要がある
        // 登録した逆順に破棄される
        SingletonLocator::Register(API::ThreadPool(), std::thread::hardware_concurrency() > 0 ? std::thread::hardware_concurrency() : 4);
        SingletonLocator::Register(API::Input());
        SingletonLocator::Register(API::Audio());
        SingletonLocator::Register(API::Timer());
        SingletonLocator::Register(API::Texture());
        SingletonLocator::Register(API::Shader());
        SingletonLocator::Register(API::Mesh());
        SingletonLocator::Register(API::Physics());
        SingletonLocator::Register(API::Scene(),
                                   []
                                   {
                                       API::Mesh().ReleasePreloadedAssets();
                                       API::Shader().ReleasePreloadedAssets();
                                       API::Texture().ReleasePreloadedAssets();
                                       API::Physics().ReleasePreloadedAssets();
                                   });
    }

    /// <summary>
    /// 登録されたすべてのシングルトンを破棄する
    /// </summary>
    void DisposeAllSingletons()
    {
        SingletonLocator::DisposeAll();
    }
}  // namespace Common
