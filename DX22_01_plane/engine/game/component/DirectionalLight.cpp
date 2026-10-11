//インクルード=================================================
#include "DirectionalLight.h"

#include <algorithm>
#include <array>

#include "engine/BufferWriter.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 点光源の初期化
        /// </summary>
        void DirectionalLight::Initialize()
        {
            m_data.enable    = TRUE;
            m_data.direction = DSMath::Vector4(0.5f, -1.0f, 0.3f, 0.0f);
            m_data.diffuse   = DSMath::Color(1.5f, 1.5f, 1.5f, 1.0f);
            m_data.ambient   = DSMath::Color(0.2f, 0.15f, 0.25f, 1.0f);
        }

        /// <summary>
        /// 点光源の位置を更新して、存在している点光源を定数バッファに書き込む
        /// </summary>
        void DirectionalLight::Update()
        {
            using BufferWriter = Graphics::Resources::BufferWriter;
            BufferWriter::WriteBuffer("DirectionalLightBuffer", m_data);
        }
    }  // namespace Component
}  // namespace Game
