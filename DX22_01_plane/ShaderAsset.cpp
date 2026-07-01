//インクルード=================================================
#include "ShaderAsset.h"

#include "ShaderManager.h"

namespace Graphics
{
    namespace Assets
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="id">シェーダーのID</param>
        /// <param name="name">シェーダーの名前</param>
        /// <param name="entryPoint">シェーダーのエントリーポイント</param>
        /// <param name="manager">シェーダーマネージャーの参照</param>
        ShaderAsset::ShaderAsset(PassKey,
                                   Graphics::Resources::ShaderID id,
                                   const std::string& name,
                                   const std::string& entryPoint,
                                   ShaderManager& manager) :
            m_shaderID(id),
            m_name(name),
            m_entryPoint(entryPoint),
            m_manager(manager)
        {}

        /// <summary>
        /// シェーダーマネージャーにシェーダーの破棄を依頼する
        /// </summary>
        ShaderAsset::~ShaderAsset()
        {
            m_manager.Release(m_shaderID, m_name);
        }
    }  // namespace Assets
}  // namespace Graphics