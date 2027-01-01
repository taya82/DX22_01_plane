//インクルード=================================================
#include "GameProfiler.h"

#ifdef ENABLE_PROFILER
namespace Game
{
    namespace Debug
    {
        namespace GameProfiler
        {
            namespace
            {
                Items g_items;
            }  // namespace

            /// <summary>
            /// ゲーム固有の計測項目を登録し、計測に使用するIDを保存する
            /// </summary>
            void Register()
            {
                g_items.trackUpload = Profiler::RegisterCPU("TrackUpload");

                g_items.desert   = Profiler::RegisterGPU("Desert");
                g_items.car      = Profiler::RegisterGPU("Car");
                g_items.sandDust = Profiler::RegisterGPU("SandDust");

                // 車両を更新していないフレームは、接地輪数を未計測として扱う。
                g_items.grounded = Profiler::RegisterCounter({.name = "Grounded", .csvName = "grounded_wheels", .initialValue = -1});
                g_items.dust     = Profiler::RegisterCounter({.name = "Dust", .csvName = "dust"});

                // タイヤ跡の区画数、テクスチャの容量、転送量と再確保回数
                g_items.tiles    = Profiler::RegisterCounter({.name = "Track tiles", .csvName = "tiles"});
                g_items.capacity = Profiler::RegisterCounter({.name = "Capacity", .csvName = "capacity"});
                g_items.textureBytes =
                    Profiler::RegisterCounter({.name = "Texture", .csvName = "track_texture_bytes", .format = Profiler::CounterFormat::MiB});
                g_items.uploadBytes =
                    Profiler::RegisterCounter({.name = "Upload", .csvName = "track_upload_bytes", .format = Profiler::CounterFormat::KiB});
                g_items.reallocations = Profiler::RegisterCounter({.name = "Allocations", .csvName = "reallocations", .highlightPositive = true});
            }

            /// <summary>
            /// ゲーム固有の計測項目のIDを取得する
            /// </summary>
            /// <returns>登録済みの計測項目のIDへの参照</returns>
            const Items& GetItems()
            {
                return g_items;
            }
        }  // namespace GameProfiler
    }  // namespace Debug
}  // namespace Game
#endif  // ENABLE_PROFILER
