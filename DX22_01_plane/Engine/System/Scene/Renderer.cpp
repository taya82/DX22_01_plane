//インクルード=================================================
#include "Renderer.h"

#include <algorithm>
#include <span>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

#include "Engine/Graphics/Resources/BufferWriter.h"
#include "Engine/System/Render/GPUProfiler.h"
#include "Engine/System/Render/PostProcess.h"
#include "Engine/System/Render/ShadowMap.h"
#include "ISceneRender.h"
#include "RenderCamera.h"
#include "RenderLight.h"
#include "Renderable.h"
#include "Scene.h"

// API
#include "Engine/API/SceneManagerAPI.h"

namespace System
{
    namespace Scene
    {
        namespace
        {
            using RenderEntries = std::tuple<std::vector<my::observer_ptr<RenderCamera>>,
                                             std::vector<my::observer_ptr<Renderable>>,
                                             std::vector<my::observer_ptr<RenderLight>>>;

            using EntriesContainer = std::unordered_map<my::observer_ptr<const Scene>, RenderEntries>;

            /// <summary>
            /// レイヤー内のオブジェクトをまとめた構造体
            /// </summary>
            struct LayerObjects
            {
                RenderLayer layer {};
                std::vector<my::observer_ptr<Renderable>> objects;
            };

#ifdef _DEBUG
            /// <summary>
            /// デバッグ描画用のエントリ
            /// </summary>
            struct DebugDrawEntry
            {
                RenderLayerId layer;
                DebugDrawFunction drawFunction;
            };
#endif

            /// <summary>
            /// レンダリング用のワークスペース
            /// </summary>
            struct RenderWorkspace
            {
                RenderEntries entries;
                std::vector<LayerObjects> layers;
#ifdef _DEBUG
                std::unordered_map<std::string, DebugDrawEntry> debugDraws;
                std::vector<std::pair<my::observer_ptr<RenderCamera>, DebugDrawFunction>> debugDrawSnapshot;
#endif
            } g;

            /// <summary>
            /// シーンごとの描画対象の登録情報を取得する
            /// </summary>
            /// <returns>シーンごとの描画対象の登録情報</returns>
            EntriesContainer& GetRegistrations()
            {
                static EntriesContainer entries;
                return entries;
            }

            /// <summary>
            /// シーンに登録された描画対象の情報を取得する
            /// </summary>
            /// <param name="scene">対象のシーン</param>
            /// <returns>描画開始時点の登録情報</returns>
            const RenderEntries& GetRenderEntries(const Scene& scene)
            {
                const auto& registrations = GetRegistrations();
                const auto it             = registrations.find(my::observer_ptr<const Scene>(&scene));
                if (it == registrations.end())
                {
                    static const RenderEntries empty;
                    return empty;
                }

                g.entries = it->second;
                return g.entries;
            }

            /// <summary>
            /// シーンに描画対象を登録する
            /// </summary>
            /// <typeparam name="T">登録する描画対象の型</typeparam>
            /// <param name="scene">対象のシーン</param>
            /// <param name="target">登録する描画対象</param>
            template<class T>
            void RegisterEntry(my::observer_ptr<const Scene> scene, T& target)
            {
                if (!scene)
                {
                    return;
                }

                auto& registrations = GetRegistrations();
                const auto it       = registrations.find(scene);

                if (it != registrations.end())
                {
                    std::get<std::vector<my::observer_ptr<T>>>(it->second).emplace_back(&target);
                    return;
                }

                // 登録内容を完成させてから追加し、例外時に空の登録が残るのを防ぐ。
                RenderEntries entries;
                std::get<std::vector<my::observer_ptr<T>>>(entries).emplace_back(&target);
                registrations.try_emplace(scene, std::move(entries));
            }

            /// <summary>
            /// シーンから描画対象の登録を解除する
            /// </summary>
            /// <typeparam name="T">登録解除する描画対象の型</typeparam>
            /// <param name="scene">対象のシーン</param>
            /// <param name="target">登録解除する描画対象</param>
            template<class T>
            void UnregisterEntry(my::observer_ptr<const Scene> scene, T& target)
            {
                // シーンが指定されていない場合は何もしない。
                if (!scene)
                {
                    return;
                }

                auto& registrations = GetRegistrations();

                // 対象シーンの登録情報を取得する。
                const auto it = registrations.find(scene);
                if (it == registrations.end())
                {
                    return;
                }

                auto& sceneRegistrations = it->second;
                auto& targets            = std::get<std::vector<my::observer_ptr<T>>>(sceneRegistrations);

                // 指定された対象を、該当する型の登録一覧から削除する。
                std::erase(targets, &target);

                // すべての登録一覧が空になった場合は、シーンの登録情報も削除する。
                const bool isEmpty =
                    std::get<0>(sceneRegistrations).empty() && std::get<1>(sceneRegistrations).empty() && std::get<2>(sceneRegistrations).empty();

                if (isEmpty)
                {
                    registrations.erase(it);
                }
            }

            /// <summary>
            /// 同じレイヤー内の登録順を維持し、利用側が指定した描画順で並べる
            /// </summary>
            /// <param name="renderables">登録された描画対象</param>
            /// <returns>レイヤーごとにまとめられたオブジェクトのリスト</returns>
            std::span<const LayerObjects> CollectLayers(const std::vector<my::observer_ptr<Renderable>>& renderables)
            {
                // 有効なレイヤーは先頭に詰め、前回より少ない場合も残りの領域を保持する。
                auto& layers      = g.layers;
                std::size_t count = 0;
                for (auto object : renderables)
                {
                    if (!object->IsRenderEnabled())
                    {
                        continue;
                    }

                    const auto layer  = object->GetRenderLayer();
                    std::size_t index = 0;
                    while (index < count && layers[index].layer.id != layer.id)
                    {
                        ++index;
                    }

                    if (index == count)
                    {
                        if (count == layers.size())
                        {
                            layers.emplace_back();
                        }
                        layers[index].layer = layer;
                        layers[index].objects.clear();
                        ++count;
                    }
                    layers[index].objects.emplace_back(object);
                }

                // 同じ描画順のレイヤーはIDの昇順とし、レイヤー内は登録順を保つ。
                auto active = std::span(layers).first(count);
                std::sort(active.begin(),
                          active.end(),
                          [](const auto& a, const auto& b)
                          {
                              return std::tie(a.layer.order, a.layer.id) < std::tie(b.layer.order, b.layer.id);
                          });
                return active;
            }

            /// <summary>
            /// 指定されたレイヤーを対象とするカメラを選択する
            /// </summary>
            /// <param name="cameras">登録されたカメラ</param>
            /// <param name="layer">対象のレイヤーID</param>
            /// <returns>選択されたカメラ、存在しない場合はnullptr</returns>
            my::observer_ptr<RenderCamera> SelectCamera(const std::vector<my::observer_ptr<RenderCamera>>& cameras, RenderLayerId layer)
            {
                for (auto camera : cameras)
                {
                    if (camera->IsRenderEnabled() && camera->IsTargetsRenderLayer(layer))
                    {
                        return camera;
                    }
                }

                return nullptr;
            }

            /// <summary>
            /// 指定されたレイヤー内のオブジェクトを描画する
            /// </summary>
            /// <param name="layer">描画するレイヤー内のオブジェクト</param>
            /// <param name="camera">描画に使用するカメラ</param>
            void DrawLayer(const LayerObjects& layer, RenderCamera& camera)
            {
                for (auto object : layer.objects)
                {
                    if (object->IsRenderEnabled() && (!object->IsFrustumCullingEnabled() || camera.Intersects(object->GetRenderBounds())))
                    {
#if defined(ENABLE_PROFILER)
                        const auto pass = object->GetGPUProfilePass();
                        System::Render::GPUProfiler::Scope gpuScope(pass, pass != Debug::Profiler::GPU::Count);
#endif
                        object->Draw(camera);
                    }
                }
            }

            /// <summary>
            /// シーンの参加者を役割別に扱い、レイヤー順に描画する
            /// </summary>
            /// <param name="scene">描画するシーン</param>
            void RenderObjects(const Scene& scene)
            {
                // 描画中の追加は次回から反映する。型判定や全Object走査は不要。
                const auto& [cameras, renderables, lights] = GetRenderEntries(scene);
                System::Render::DisableShadowMap();

                // DirectionalLightBufferに最初に見つかった有効なライトの情報を書き込む
                DirectionalLightData lightData {};
                for (auto light : lights)
                {
                    if (light->IsRenderEnabled())
                    {
                        lightData = light->GetLightData();
                        break;
                    }
                }
                Graphics::Resources::BufferWriter::WriteBuffer("DirectionalLightBuffer", lightData);

#ifdef _DEBUG
                // 描画中に登録・解除されても、現在のシーンでは開始時の一覧を使用する。
                for (const auto& [name, entry] : g.debugDraws)
                {
                    if (auto camera = SelectCamera(cameras, entry.layer))
                    {
                        g.debugDrawSnapshot.emplace_back(camera, entry.drawFunction);
                    }
                }
#endif

                my::observer_ptr<RenderCamera> currentCamera;
                const auto finishCamera = [&]()
                {
                    if (!currentCamera)
                    {
                        return;
                    }

                    System::Render::ApplyPostProcess(currentCamera->GetRadialBlurWidth(), currentCamera->IsBloomEnabled());
#ifdef _DEBUG
                    // 次のカメラに切り替える前に、同じカメラの設定で一度だけ描画する。
                    for (auto& [camera, drawFunction] : g.debugDrawSnapshot)
                    {
                        if (camera == currentCamera)
                        {
                            drawFunction(scene);
                            camera.reset();
                        }
                    }
#endif
                };

                for (const auto& layer : CollectLayers(renderables))
                {
                    // このレイヤーの描画に使用するカメラを取得する。
                    auto camera = SelectCamera(cameras, layer.layer.id);
                    if (!camera)
                    {
                        continue;
                    }

                    // カメラが切り替わった場合のみ、シャドウマップと描画設定を更新する。
                    if (currentCamera != camera)
                    {
                        finishCamera();

                        // 前のカメラで使用していたシャドウマップを無効にする。
                        System::Render::DisableShadowMap();

                        // 描画が有効で、影を落とし、カメラの描画対象レイヤーに属するか判定する。
                        const auto castsForCamera = [&](auto object)
                        {
                            return object->IsRenderEnabled() && object->IsCastsShadows() && camera->IsTargetsRenderLayer(object->GetRenderLayer().id);
                        };

                        const bool hasShadowCasters = std::any_of(renderables.begin(), renderables.end(), castsForCamera);

                        // 対象が存在し、シャドウマップへの描画を開始できた場合に影を更新する。
                        if (hasShadowCasters && System::Render::BeginShadowMap(camera->GetShadowFocus()))
                        {
                            PROFILE_GPU(Shadow);
                            for (auto object : renderables)
                            {
                                if (!castsForCamera(object))
                                {
                                    continue;
                                }

                                // 影用の簡易形状をシャドウマップに描画する。
                                System::Render::DrawShadowBox(object->GetShadowProxyMatrix());
                            }

                            System::Render::EndShadowMap();
                        }

                        // 通常描画に使用するカメラ設定を反映する。
                        camera->Adapt();
                        currentCamera = camera;
                    }

                    // 選択したカメラで、このレイヤーを描画する。
                    DrawLayer(layer, *camera);
                }
                finishCamera();
#ifdef _DEBUG
                g.debugDrawSnapshot.clear();
#endif
            }
        }  // namespace

        /// <summary>
        /// シーンに描画対象を登録する
        /// </summary>
        /// <param name="scene">登録先のシーン</param>
        /// <param name="target">登録する描画対象</param>
        void Register(my::observer_ptr<const Scene> scene, ISceneRender& target)
        {
            if (!scene)
            {
                return;
            }

            // 型を判定して、適切な登録関数を呼び出す
            switch (target.GetRenderType())
            {
                case RenderType::Camera:
                    RegisterEntry(scene, static_cast<RenderCamera&>(target));
                    break;
                case RenderType::Renderable:
                    RegisterEntry(scene, static_cast<Renderable&>(target));
                    break;
                case RenderType::Light:
                    RegisterEntry(scene, static_cast<RenderLight&>(target));
                    break;
            }
        }

        /// <summary>
        /// シーンから描画対象を登録解除する
        /// </summary>
        /// <param name="scene">登録先のシーン</param>
        /// <param name="target">登録解除する描画対象</param>
        void Unregister(my::observer_ptr<const Scene> scene, ISceneRender& target)
        {
            if (!scene)
            {
                return;
            }

            // 型を判定して、適切な登録解除関数を呼び出す
            switch (target.GetRenderType())
            {
                case RenderType::Camera:
                    UnregisterEntry(scene, static_cast<RenderCamera&>(target));
                    break;
                case RenderType::Renderable:
                    UnregisterEntry(scene, static_cast<Renderable&>(target));
                    break;
                case RenderType::Light:
                    UnregisterEntry(scene, static_cast<RenderLight&>(target));
                    break;
            }
        }

#ifdef _DEBUG
        /// <summary>
        /// レイヤーに対応するデバッグ描画関数を登録する
        /// </summary>
        /// <param name="name">登録名</param>
        /// <param name="layer">描画に使用するカメラの選択対象となるレイヤーID</param>
        /// <param name="drawFunction">シーンごとに呼び出す描画関数</param>
        void RegisterDebugDraw(std::string name, RenderLayerId layer, DebugDrawFunction drawFunction)
        {
            if (name.empty() || !drawFunction)
            {
                return;
            }

            g.debugDraws.insert_or_assign(std::move(name), DebugDrawEntry {layer, std::move(drawFunction)});
        }

        /// <summary>
        /// 名前に一致するデバッグ描画関数の登録を解除する
        /// </summary>
        /// <param name="name">登録名</param>
        void UnregisterDebugDraw(const std::string& name)
        {
            g.debugDraws.erase(name);
        }
#endif

        /// <summary>
        /// シーンの描画
        /// </summary>
        void Render()
        {
            // シーンごとに描画対象を取得し、レイヤー順に描画する
            API::Scene().ForEachScene(
                [](const Scene& scene)
                {
                    RenderObjects(scene);
                });
        }

        /// <summary>
        /// シーン描画で使用するリソースを解放する
        /// </summary>
        void FinalizeRenderer()
        {
            g = {};

            // ShaderManagerとThreadPoolが有効な間に影用シェーダーの参照を解放する。
            System::Render::FinalizeShadowMap();
            System::Render::FinalizePostProcess();
        }
    }  // namespace Scene
}  // namespace System
