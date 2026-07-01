//インクルード=================================================
#include "SingletonLocator.h"

#include <thread>

// API
#include "api/AudioManagerAPI.h"
#include "api/InputManagerAPI.h"
#include "api/MeshManagerAPI.h"
#include "api/PhysicsManagerAPI.h"
#include "api/SceneManagerAPI.h"
#include "api/ShaderManagerAPI.h"
#include "api/TextureManagerAPI.h"
#include "api/ThreadPoolAPI.h"
#include "api/TimerAPI.h"

namespace Common
{
    /// <summary>
    /// シングルトンを有効化する
    /// </summary>
    void AwakeAllSingletons()
    {
        // 登録の順番は依存関係を考慮して決める必要がある
        // 登録した逆順に破棄される
        SingletonLocator::Regist(API::ThreadPool(),
                                 std::thread::hardware_concurrency() > 0 ? std::thread::hardware_concurrency() : 4);
        SingletonLocator::Regist(API::Input());
        SingletonLocator::Regist(API::Audio());
        SingletonLocator::Regist(API::Timer());
        SingletonLocator::Regist(API::Texture());
        SingletonLocator::Regist(API::Shader());
        SingletonLocator::Regist(API::Mesh());
        SingletonLocator::Regist(API::Scene());
        SingletonLocator::Regist(API::Physics());
    }

    /// <summary>
    /// 登録されたすべてのシングルトンを破棄する
    /// </summary>
    void DisposeAllSingletons()
    {
        SingletonLocator::DisposeAll();
    }
}  // namespace Common