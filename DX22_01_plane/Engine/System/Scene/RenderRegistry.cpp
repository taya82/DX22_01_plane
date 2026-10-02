//インクルード=================================================
#include "RenderRegistry.h"

#include <algorithm>

namespace System
{
    namespace Scene
    {
        namespace
        {
            /// <summary>
            /// レジストリに登録されるエントリ
            /// </summary>
            /// <typeparam name="T">エントリの型</typeparam>
            template<class T>
            struct Entry
            {
                my::observer_ptr<const Scene> scene;
                my::observer_ptr<T> object;
            };

            /// <summary>
            /// レジストリ本体
            /// </summary>
            struct Registry
            {
                std::vector<Entry<IRenderCamera>> cameras;
                std::vector<Entry<IRenderable>> renderables;
            };

            /// <summary>
            /// レジストリを取得する
            /// </summary>
            /// <returns>レジストリの参照</returns>
            Registry& GetRegistry()
            {
                static Registry registry;
                return registry;
            }

            /// <summary>
            /// エントリを登録する
            /// </summary>
            /// <typeparam name="T">エントリの型</typeparam>
            /// <param name="entries">エントリの集合</param>
            /// <param name="scene">シーン</param>
            /// <param name="object">エントリのオブジェクト</param>
            template<class T>
            void Register(std::vector<Entry<T>>& entries, const Scene& scene, T& object)
            {
                // Initializeが再度呼ばれても重複登録しない。
                const auto found = std::find_if(entries.begin(),
                                                entries.end(),
                                                [&object](const auto& entry)
                                                {
                                                    return entry.object == &object;
                                                });
                if (found == entries.end())
                {
                    entries.push_back({&scene, &object});
                }
            }

            /// <summary>
            /// エントリを登録解除する
            /// </summary>
            /// <typeparam name="T">エントリの型</typeparam>
            /// <param name="entries">エントリの集合</param>
            /// <param name="object">エントリのオブジェクト</param>
            template<class T>
            void Unregister(std::vector<Entry<T>>& entries, T& object)
            {
                std::erase_if(entries,
                              [&object](const auto& entry)
                              {
                                  return entry.object == &object;
                              });
            }
        }  // namespace

        /// <summary>
        /// カメラを登録する
        /// </summary>
        /// <param name="scene">シーン</param>
        /// <param name="camera">カメラ</param>
        void RenderRegistry::RegisterCamera(const Scene& scene, IRenderCamera& camera)
        {
            Register(GetRegistry().cameras, scene, camera);
        }

        /// <summary>
        /// カメラの登録を解除する
        /// </summary>
        /// <param name="camera">カメラ</param>
        void RenderRegistry::UnregisterCamera(IRenderCamera& camera)
        {
            Unregister(GetRegistry().cameras, camera);
        }

        /// <summary>
        /// レンダラブルを登録する
        /// </summary>
        /// <param name="scene">シーン</param>
        /// <param name="renderable">レンダラブル</param>
        void RenderRegistry::RegisterRenderable(const Scene& scene, IRenderable& renderable)
        {
            Register(GetRegistry().renderables, scene, renderable);
        }

        /// <summary>
        /// レンダラブルの登録を解除する
        /// </summary>
        /// <param name="renderable">レンダラブル</param>
        void RenderRegistry::UnregisterRenderable(IRenderable& renderable)
        {
            Unregister(GetRegistry().renderables, renderable);
        }

        /// <summary>
        /// シーンに関連するレンダラブルとカメラのエントリを取得する
        /// </summary>
        /// <param name="scene">シーン</param>
        /// <returns>レンダラブルとカメラのエントリ</returns>
        RenderEntries RenderRegistry::GetEntries(const Scene& scene)
        {
            RenderEntries result;
            for (const auto& entry : GetRegistry().cameras)
            {
                if (entry.scene == &scene)
                {
                    result.cameras.push_back(entry.object);
                }
            }
            for (const auto& entry : GetRegistry().renderables)
            {
                if (entry.scene == &scene)
                {
                    result.renderables.push_back(entry.object);
                }
            }
            return result;
        }
    }  // namespace Scene
}  // namespace System
