#pragma once

#include <my/observer_ptr.h>
#include <vector>

#include "IRenderCamera.h"
#include "IRenderable.h"

namespace System
{
    namespace Scene
    {
        class Scene;

        /// <summary>
        /// レンダリングエントリの集合
        /// </summary>
        struct RenderEntries
        {
            // 所有権は登録元にあり、ここでは参照だけを保持する。
            std::vector<my::observer_ptr<IRenderCamera>> cameras;
            std::vector<my::observer_ptr<IRenderable>> renderables;
        };

        /// <summary>
        /// <para>レンダリングエントリの登録と取得を管理する</para>
        /// <para>登録元は破棄前に必ず解除する</para>
        /// </summary>
        class RenderRegistry
        {
        public:
            // シーンで使うるカメラの登録と解除
            static void RegisterCamera(const Scene& scene, IRenderCamera& camera);
            static void UnregisterCamera(IRenderCamera& camera);

            // シーンで描画するオブジェクトの登録と解除
            static void RegisterRenderable(const Scene& scene, IRenderable& renderable);
            static void UnregisterRenderable(IRenderable& renderable);

            [[nodiscard]] static RenderEntries GetEntries(const Scene& scene);

        private:
            RenderRegistry() = delete;
        };
    }  // namespace Scene
}  // namespace System
