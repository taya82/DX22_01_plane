#pragma once

#include <my/observer_ptr.h>

namespace System
{
    namespace Scene
    {
        class Scene;
        class ISceneRender;

        // 描画基底の構築・破棄から呼ぶ。sceneがnullptrの場合は何もしない。
        void Register(my::observer_ptr<const Scene> scene, ISceneRender& target);
        void Unregister(my::observer_ptr<const Scene> scene, ISceneRender& target);

        // シーンの描画
        void Render();

        // 描画用リソースの解放。ShaderManagerとDirectXの終了前に呼ぶ。
        void FinalizeRenderer();
    }  // namespace Scene
}  // namespace System
