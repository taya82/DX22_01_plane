//インクルード=================================================
#include "ShaderContainer.h"

#include "Shader.h"

namespace Graphics
{
    namespace Resources
    {
        /// <summary>
        /// 指定されたIDのシェーダーを追加
        /// </summary>
        /// <param name="id">シェーダーのID</param>
        /// <param name="shader">追加するシェーダー</param>
        void ShaderContainer::AddShader(ShaderID id, std::unique_ptr<Shader> shader)
        {
            if (shader)
            {
                m_storage.emplace(id, std::move(shader));
            }
        }

        /// <summary>
        /// 指定されたIDのシェーダーを取得
        /// </summary>
        /// <param name="id">シェーダーのID</param>
        /// <returns>
        /// <para>指定されたIDのテクスチャへのポインタ</para>
        /// <para>該当するテクスチャが無ければ nullptr を返す</para>
        /// </returns>
        my::observer_ptr<Shader> ShaderContainer::FindShader(ShaderID id) const
        {
            auto it = m_storage.find(id);
            if (it != m_storage.end())
            {
                return my::observer_ptr(it->second);
            }

            return nullptr;
        }

        /// <summary>
        /// 指定されたIDのシェーダーを削除
        /// </summary>
        /// <param name="id">シェーダーのID</param>
        void ShaderContainer::RemoveShader(ShaderID id)
        {
            m_storage.erase(id);
        }
    }  // namespace Resources
}  // namespace Graphics