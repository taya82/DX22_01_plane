//インクルード=================================================
#include "Shader.h"

#include <utility>

#include "ShaderManager.h"

namespace Graphics
{
    namespace Assets
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="data">シェーダーアセットの初期化データ</param>
        /// <param name="manager">シェーダーマネージャーの参照</param>
        Shader::Shader(PassKey, Data data, ShaderManager& manager) :
            m_data(std::move(data)),
            m_manager(manager)
        {}

        /// <summary>
        /// シェーダーマネージャーにシェーダーの破棄を依頼する
        /// </summary>
        Shader::~Shader()
        {
            m_manager.Release(m_data.id, m_data.name);
        }
    }  // namespace Assets
}  // namespace Graphics