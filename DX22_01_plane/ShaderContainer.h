#pragma once

#include <memory>
#include <my/observer_ptr.h>
#include <unordered_map>

#include "ShaderID.h"

namespace Graphics
{
    namespace Resources
    {
        class Shader;

        /// <summary>
        /// シェーダーの実データを格納するクラス
        /// </summary>
        class ShaderContainer
        {
        private:
            std::unordered_map<ShaderID, std::unique_ptr<Shader>> m_storage;

        public:
            // 追加と削除
            void AddShader(ShaderID id, std::unique_ptr<Shader> shader);
            void RemoveShader(ShaderID id);

            // 取得
            [[nodiscard]] my::observer_ptr<Shader> FindShader(ShaderID id) const;
        };
    }  // namespace Resources
}  // namespace Graphics