//インクルード=================================================
#include "Renderer.h"

#include <algorithm>
#include <map>
#include <my/observer_ptr.h>
#include <vector>

#include "RenderRegistry.h"

// API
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
            /// <param name="entries">レンダリング対象のエントリ</param>
            /// <returns>レイヤーごとにまとめられたオブジェクトのリスト</returns>
            std::vector<LayerObjects> CollectLayers(const RenderEntries& entries)
            {
                // 同じレイヤーIDのオブジェクトをまとめる
                std::map<RenderLayerId, LayerObjects> groups;
                for (auto object : entries.renderables)
                {
                    if (object->IsRenderEnabled())
                    {
                        const auto layer = object->GetRenderLayer();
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
                std::stable_sort(layers.begin(), layers.end(), [](const auto& a, const auto& b)
                {
                    return a.layer.order < b.layer.order;
                });
                return layers;
            }

            /// <summary>
            /// 指定されたレイヤーを対象とするカメラを選択する
            /// </summary>
            /// <param name="entries">レンダリング対象のエントリ</param>
            /// <param name="layer">対象のレイヤーID</param>
            /// <returns>選択されたカメラ、存在しない場合はnullptr</returns>
            my::observer_ptr<IRenderCamera> SelectCamera(const RenderEntries& entries, RenderLayerId layer)
            {
                for (auto camera : entries.cameras)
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
            /// シーン内のすべてのレイヤーを描画する
            /// </summary>
            /// <param name="scene">描画するシーン</param>
            void RenderScene(const Scene& scene)
            {
                const auto entries = RenderRegistry::GetEntries(scene);

                my::observer_ptr<IRenderCamera> currentCamera;
                for (const auto& layer : CollectLayers(entries))
                {
                    // レイヤーに対応するカメラを選択する
                    auto camera = SelectCamera(entries, layer.layer.id);
                    if (!camera)
                    {
                        continue;
                    }
                    if (currentCamera != camera)
                    {
                        // カメラが切り替わった場合は、カメラの設定を反映する
                        camera->Adapt();
                        currentCamera = camera;
                    }
                    DrawLayer(layer, *camera);
                }
            }
        }

        /// <summary>
        /// シーンの描画を行う
        /// </summary>
        void Render()
        {
            API::Scene().ForEachScene(RenderScene);
        }
    }  // namespace Scene
}  // namespace System
