//インクルード=================================================
#include "RenderState.h"

#include "Device.h"
#include "Pipeline.h"

namespace System
{
    namespace Render
    {
        /// <summary>
        /// 描画状態のオーバーライドをスコープ内で適用するクラスのコンストラクタ
        /// </summary>
        /// <param name="settings">オーバーライドする描画状態</param>
        RenderStateScope::RenderStateScope(const RenderStateSettings& settings) :
            m_settings(settings)
        {
            auto context = GetDeviceContext();
            if (m_settings.depthReadOnly)
            {
                context->OMGetDepthStencilState(m_depth.GetAddressOf(), &m_stencilRef);
                SetDepthReadOnly();
            }
            if (m_settings.doubleSided)
            {
                context->RSGetState(m_rasterizer.GetAddressOf());
                SetDoubleSided();
            }
            if (m_settings.blend)
            {
                context->OMGetBlendState(m_blend.GetAddressOf(), m_blendFactors, &m_sampleMask);
                SetBlendState(*m_settings.blend);
            }
        }

        /// <summary>
        /// 描画状態のオーバーライドをスコープ終了時に復元するクラスのデストラクタ
        /// </summary>
        RenderStateScope::~RenderStateScope()
        {
            auto context = GetDeviceContext();
            if (m_settings.depthReadOnly)
            {
                context->OMSetDepthStencilState(m_depth.Get(), m_stencilRef);
            }
            if (m_settings.doubleSided)
            {
                context->RSSetState(m_rasterizer.Get());
            }
            if (m_settings.blend)
            {
                context->OMSetBlendState(m_blend.Get(), m_blendFactors, m_sampleMask);
            }
        }

    }  // namespace Render
}  // namespace System
