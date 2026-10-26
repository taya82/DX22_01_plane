//インクルード=================================================
#include "Renderer.h"

#include <algorithm>
#include <map>
#include <mutex>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

#include "ISceneRender.h"
#include "RenderCamera.h"
#include "RenderLight.h"
#include "Renderable.h"
#include "Scene.h"
#include "engine/BufferWriter.h"
#include "engine/system/render/ShadowMap.h"

// API
#include "engine/api/SceneManagerAPI.h"

namespace System
{
    namespace Scene
    {
        namespace
        {
            using RenderEntries = std::tuple<std::vector<my::observer_ptr<RenderCamera>>,
                                             std::vector<my::observer_ptr<Renderable>>,
                                             std::vector<my::observer_ptr<RenderLight>>>;

            /// <summary>
            /// レイヤー内のオブジェクトをまとめた構造体
            /// </summary>
            struct LayerObjects
            {
                RenderLayer layer;
                std::vector<my::observer_ptr<Renderable>> objects;
            };

            /// <summary>
            /// シーンごとの描画対象の登録情報を取得する
            /// </summary>
            /// <returns>シーンごとの描画対象の登録情報</returns>
            auto& GetRegistrations()
            {
                static std::unordered_map<my::observer_ptr<const Scene>, RenderEntries> entries;
                return entries;
            }

            /// <summary>
            /// シーンごとの描画対象の登録情報にアクセスするためのミューテックスを取得する
            /// </summary>
            /// <returns>シーンごとの描画対象の登録情報にアクセスするためのミューテックス</returns>
            std::mutex& GetRegistrationMutex()
            {
                static std::mutex mutex;
                return mutex;
            }

            /// <summary>
            /// シーンに登録された描画対象の情報を取得する
            /// </summary>
            /// <param name="scene">対象のシーン</param>
            /// <returns>シーンに登録された描画対象の情報</returns>
            RenderEntries GetRenderEntries(const Scene& scene)
            {
                std::lock_guard lock(GetRegistrationMutex());
                const auto& registrations = GetRegistrations();
                const auto it             = registrations.find(my::observer_ptr<const Scene>(&scene));
                return it == registrations.end() ? RenderEntries {} : it->second;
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
                std::lock_guard lock(GetRegistrationMutex());
                auto& registrations = GetRegistrations();
                auto [it, inserted] = registrations.try_emplace(scene);
                try
                {
                    std::get<std::vector<my::observer_ptr<T>>>(it->second).emplace_back(&target);
                }
                catch (...)
                {
                    if (inserted)
                    {
                        registrations.erase(it);
                    }
                    throw;
                }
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
                if (!scene)
                {
                    return;
                }
                std::lock_guard lock(GetRegistrationMutex());
                auto& registrations = GetRegistrations();
                const auto it       = registrations.find(scene);
                if (it == registrations.end())
                {
                    return;
                }
                std::erase(std::get<std::vector<my::observer_ptr<T>>>(it->second), &target);
                if (std::get<0>(it->second).empty() && std::get<1>(it->second).empty()
                    && std::get<2>(it->second).empty())
                {
                    registrations.erase(it);
                }
            }

            /// <summary>
            /// 同じレイヤー内の登録順を維持し、利用側が指定した描画順で並べる
            /// </summary>
            /// <param name="renderables">登録された描画対象</param>
            /// <returns>レイヤーごとにまとめられたオブジェクトのリスト</returns>
            std::vector<LayerObjects> CollectLayers(const std::vector<my::observer_ptr<Renderable>>& renderables)
            {
                // 同じレイヤーIDのオブジェクトをまとめる
                std::map<RenderLayerId, LayerObjects> groups;
                for (auto object : renderables)
                {
                    if (object->IsRenderEnabled())
                    {
                        const auto layer    = object->GetRenderLayer();
                        auto [it, inserted] = groups.try_emplace(layer.id, LayerObjects {layer, {}});
                        it->second.objects.emplace_back(object);
                    }
                }

                // レイヤーIDの昇順でソートする
                std::vector<LayerObjects> layers;
                for (auto& [id, group] : groups)
                {
                    layers.emplace_back(std::move(group));
                }
                std::stable_sort(layers.begin(),
                                 layers.end(),
                                 [](const auto& a, const auto& b)
                                 {
                                     return a.layer.order < b.layer.order;
                                 });
                return layers;
            }

            /// <summary>
            /// 指定されたレイヤーを対象とするカメラを選択する
            /// </summary>
            /// <param name="cameras">登録されたカメラ</param>
            /// <param name="layer">対象のレイヤーID</param>
            /// <returns>選択されたカメラ、存在しない場合はnullptr</returns>
            my::observer_ptr<RenderCamera> SelectCamera(const std::vector<my::observer_ptr<RenderCamera>>& cameras,
                                                        RenderLayerId layer)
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
                    if (object->IsRenderEnabled() && camera.Intersects(object->GetRenderBounds()))
                    {
                        object->Draw();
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
                const auto [cameras, renderables, lights] = GetRenderEntries(scene);
                System::Render::DisableShadowMap();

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

                my::observer_ptr<RenderCamera> currentCamera;
                for (const auto& layer : CollectLayers(renderables))
                {
                    auto camera = SelectCamera(cameras, layer.layer.id);
                    if (!camera)
                    {
                        continue;
                    }
                    if (currentCamera != camera)
                    {
                        System::Render::DisableShadowMap();
                        const auto castsForCamera = [&](auto object)
                        {
                            return object->IsRenderEnabled() && object->IsCastsShadows()
                                   && camera->IsTargetsRenderLayer(object->GetRenderLayer().id);
                        };
                        if (std::any_of(renderables.begin(), renderables.end(), castsForCamera)
                            && System::Render::BeginShadowMap(camera->GetShadowFocus()))
                        {
                            // Include offscreen casters; hardware clips the proxy against the light volume.
                            for (auto object : renderables)
                            {
                                if (castsForCamera(object))
                                {
                                    System::Render::DrawShadowBox(object->GetShadowProxyMatrix());
                                }
                            }
                            System::Render::EndShadowMap();
                        }
                        camera->Adapt();
                        currentCamera = camera;
                    }
                    DrawLayer(layer, *camera);
                }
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

        /// <summary>
        /// シーンの描画
        /// </summary>
        void Render()
        {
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
            // ShaderManagerとThreadPoolが有効な間に影用シェーダーの参照を解放する。
            System::Render::FinalizeShadowMap();
        }
    }  // namespace Scene
}  // namespace System
