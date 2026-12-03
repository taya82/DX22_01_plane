#pragma once

#include "Engine/Common/Noncopyable.h"

namespace System
{
    namespace Scene
    {
        /// <summary>
        /// 描画対象の種類
        /// </summary>
        enum class RenderType
        {
            Camera,
            Renderable,
            Light,
        };

        /// <summary>
        /// シーンの描画に参加するオブジェクトの共通インターフェース
        /// </summary>
        class ISceneRender : private Common::NonCopyable
        {
        public:
            virtual ~ISceneRender() = default;

            [[nodiscard]] virtual RenderType GetRenderType() const = 0;
            [[nodiscard]] virtual bool IsRenderEnabled() const     = 0;
        };
    }  // namespace Scene
}  // namespace System
