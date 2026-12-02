//インクルード=================================================
#include "SingletonLocator.h"

#include <thread>

// API
#include "engine/api/AudioManagerAPI.h"
#include "engine/api/InputManagerAPI.h"
#include "engine/api/MeshManagerAPI.h"
#include "engine/api/PhysicsManagerAPI.h"
#include "engine/api/SceneManagerAPI.h"
#include "engine/api/ShaderManagerAPI.h"
#include "engine/api/TextureManagerAPI.h"
#include "engine/api/ThreadPoolAPI.h"
#include "engine/api/TimerAPI.h"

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
        SingletonLocator::Register(API::Scene(), []
        {
            API::Mesh().ReleasePreloadedAssets();
            API::Shader().ReleasePreloadedAssets();
            API::Texture().ReleasePreloadedAssets();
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
