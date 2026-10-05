//インクルード=================================================
#include "Renderer.h"

#include <algorithm>
#include <map>
#include <span>
#include <vector>

#include "IRenderCamera.h"
#include "IRenderable.h"
#include "Scene.h"
#include "engine/system/object/Object.h"
#include "engine/api/SceneManagerAPI.h"

namespace System
{
    namespace Scene
    {
        namespace
        {
            /// <summary>
            /// レイヤー内のオブジェクトをまとめた構造体
            /// </summary>
            struct LayerObjects
            {
                RenderLayer layer;
                std::vector<my::observer_ptr<IRenderable>> objects;
            };

            /// <summary>
            /// 同じレイヤー内の登録順を維持し、利用側が指定した描画順で並べる
            /// </summary>
            /// <param name="renderables">登録された描画対象</param>
            /// <returns>レイヤーごとにまとめられたオブジェクトのリスト</returns>
            std::vector<LayerObjects> CollectLayers(const std::vector<my::observer_ptr<IRenderable>>& renderables)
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
            my::observer_ptr<IRenderCamera> SelectCamera(const std::vector<my::observer_ptr<IRenderCamera>>& cameras,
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
            void DrawLayer(const LayerObjects& layer, IRenderCamera& camera)
            {
                for (auto object : layer.objects)
                {
                    // カメラの視錐台に入っているオブジェクトのみ描画する
                    if (object->IsRenderEnabled() && camera.Intersects(object->GetRenderBounds()))
                    {
                        object->Draw();
                    }
                }
            }

            /// <summary>
            /// シーンの参加者を役割別に扱い、レイヤー順に描画する
            /// </summary>
            /// <param name="objects">描画対象のシーン参加者一覧</param>
            void RenderObjects(std::span<const my::observer_ptr<Object::Object>> objects)
            {
                // 描画を始める前に一覧を作り、描画中の追加は次の描画から反映する。
                std::vector<my::observer_ptr<IRenderCamera>> cameras;
                std::vector<my::observer_ptr<IRenderable>> renderables;
                for (auto object : objects)
                {
                    auto* participant = dynamic_cast<ISceneRender*>(object.get());
                    if (!participant)
                    {
                        continue;
                    }
                    // GetRenderTypeと派生インターフェースの対応は各実装が保証する。
                    switch (participant->GetRenderType())
                    {
                        case RenderType::Camera:
                            cameras.emplace_back(static_cast<IRenderCamera*>(participant));
                            break;
                        case RenderType::Renderable:
                            renderables.emplace_back(static_cast<IRenderable*>(participant));
                            break;
                    }
                }

                my::observer_ptr<IRenderCamera> currentCamera;
                for (const auto& layer : CollectLayers(renderables))
                {
                    auto camera = SelectCamera(cameras, layer.layer.id);
                    if (!camera)
                    {
                        continue;
                    }
                    if (currentCamera != camera)
                    {
                        camera->Adapt();
                        currentCamera = camera;
                    }
                    DrawLayer(layer, *camera);
                }
            }
        }  // namespace

        /// <summary>
        /// シーンの描画
        /// </summary>
        void Render()
        {
            API::Scene().ForEachScene(
                [](const Scene& scene)
                {
                    RenderObjects(scene.GetObjects());
                });
        }
    }  // namespace Scene
}  // namespace System