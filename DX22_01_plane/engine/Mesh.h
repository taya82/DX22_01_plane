#pragma once

#include <cstdint>
#include <vector>

#include "IMesh.h"
#include "MeshBuffer.h"

namespace Graphics
{
    namespace Resources
    {
        /// <summary>
        /// メッシュを表現するクラス
        /// 頂点座標群、インデックスデータ群、サブセット群を格納する
        /// </summary>
        /// <typeparam name="TVertex">頂点データの型</typeparam>
        template<typename TVertex>
        class Mesh : public IMesh
        {
        public:
            /// <summary>
            /// バッファをバインドする
            /// </summary>
            void BindBuffer() const override
            {
                m_meshBuffer.Bind();
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetVertices() const -> const std::vector<TVertex>&
            {
                return m_vertices;
            }

            [[nodiscard]] auto GetIndices() const -> const std::vector<uint32_t>&
            {
                return m_indices;
            }

            [[nodiscard]] auto GetVertexCount() const -> size_t
            {
                return m_vertices.size();
            }

            [[nodiscard]] auto GetIndexCount() const -> size_t
            {
                return m_indices.size();
            }

            [[nodiscard]] auto GetBufferDesc() const -> const MeshBuffer::Description&
            {
                return m_meshBuffer.GetDesc();
            }

        protected:
            std::vector<TVertex> m_vertices;  // 頂点座標群
            std::vector<uint32_t> m_indices;  // インデックスデータ群
            MeshBuffer m_meshBuffer;          // メッシュバッファ
        };
    }  // namespace Resources
}  // namespace Graphics