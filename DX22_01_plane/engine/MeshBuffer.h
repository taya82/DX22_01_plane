#pragma once

#include <Windows.h>
#include <d3d11.h>

#include <my/observer_ptr.h>
#include <string>
#include <wrl/client.h>

#include "common/NonCopyable.h"

using Microsoft::WRL::ComPtr;

namespace Graphics
{
    namespace Resources
    {
        /// <summary>
        /// 頂点バッファとインデックスバッファを一括管理するクラス
        /// </summary>
        class MeshBuffer : private Common::NonCopyable
        {
        public:
            /// <summary>
            /// バッファ生成に必要な情報をまとめた構造体
            /// </summary>
            struct Description
            {
                my::observer_ptr<const void> pVertex = nullptr;  // 頂点データの先頭ポインタ
                UINT vertexSize                      = 0;        // 頂点1つのサイズ（sizeof(頂点構造体)）
                UINT vertexCount                     = 0;        // 頂点の総数
                bool isWrite                         = false;    // CPU書き込みを許可するか（動的更新する場合はtrue）

                my::observer_ptr<const void> pIndex = nullptr;  // インデックスデータの先頭ポインタ（不要ならnullptr）
                UINT indexSize                      = 0;        // インデックス1つのサイズ（2 or 4）
                UINT indexCount                     = 0;        // インデックスの総数

                D3D_PRIMITIVE_TOPOLOGY topology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;  // トポロジー
            };

        public:
            MeshBuffer() = default;

            // バッファの生成
            [[nodiscard]] bool Create(const Description& desc);

            // 頂点バッファの動的書き換え
            [[nodiscard]] bool Modify(my::observer_ptr<const void> pVertex);

            // IAステージへのバインド（描画前に呼ぶ）
            void Bind() const;

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetDesc() const -> const Description&
            {
                return m_desc;
            }

        private:
            ComPtr<ID3D11Buffer> m_pVertexBuffer;  // 頂点バッファ
            ComPtr<ID3D11Buffer> m_pIndexBuffer;   // インデックスバッファ
            Description m_desc;                    // 生成時のバッファ情報

        private:
            [[nodiscard]] bool CreateVertexBuffer(my::observer_ptr<const void> pVertex,
                                                  UINT size,
                                                  UINT count,
                                                  bool isWrite);
            [[nodiscard]] bool CreateIndexBuffer(my::observer_ptr<const void> pIndex, UINT size, UINT count);
        };
    }  // namespace Resources
}  // namespace Graphics
