#pragma once

#include <my/observer_ptr.h>

struct ID3D11ShaderResourceView;

namespace Graphics
{
    namespace Data
    {
        /// <summary>
        /// テクスチャの構築結果
        /// </summary>
        struct TextureBuildResult
        {
            int width  = 0;
            int height = 0;

            // SRVの所有権はGraphics::Resources::Textureが保持する。
            my::observer_ptr<ID3D11ShaderResourceView> pSRV = nullptr;
        };
    }  // namespace Data
}  // namespace Graphics
