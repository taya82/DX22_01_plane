#pragma once

#include <SimpleMath.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

#include "Renderer.h"
#include "engine/common/TypeInfoMacro.h"

namespace Graphics
{
    namespace Assets
    {
        class MeshAsset;
    }
}  // namespace Graphics

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// <para>メッシュを描画するコンポーネント</para>
        /// </summary>
        class MeshRenderer : public Renderer
        {
            TYPE_INFO(MeshRenderer, &Renderer::s_typeInfo);

        private:
            // メッシュ情報
            std::shared_ptr<const Graphics::Assets::MeshAsset> m_pMesh;

            // サブセットごとに追加適用するローカル行列
            std::vector<DirectX::SimpleMath::Matrix> m_subsetLocalMatrices;

            // ボーン行列
            std::vector<DirectX::SimpleMath::Matrix> m_boneMatrices;

        private:
            void BeforeDraw();

            // 指定したワールド行列を定数バッファへ書き込む
            void WriteWorldBuffer(const DirectX::SimpleMath::Matrix& world) const;

        public:
            void Initialize() override;

            void Draw() override;

        public:
            // --- 検索 ---

            /// <summary>
            /// メッシュ名から最初に一致したサブセットのインデックスを取得する
            /// </summary>
            [[nodiscard]] std::optional<std::size_t> FindSubsetIndex(std::string_view meshName) const;

            /// <summary>
            /// メッシュ名に一致するすべてのサブセットのインデックスを取得する
            /// </summary>
            [[nodiscard]] std::vector<std::size_t> FindSubsetIndices(std::string_view meshName) const;

        public:
            // --- セッター ---

            void SetMesh(std::shared_ptr<const Graphics::Assets::MeshAsset> mesh);

            /// <summary>
            /// 指定したサブセットへ追加のローカル行列を設定する
            /// </summary>
            [[nodiscard]] bool SetSubsetLocalMatrix(
                std::size_t subsetIndex,
                const DirectX::SimpleMath::Matrix& matrix);

            /// <summary>
            /// メッシュ名に一致するすべてのサブセットへ追加のローカル行列を設定する
            /// </summary>
            [[nodiscard]] bool SetSubsetLocalMatrix(
                std::string_view meshName,
                const DirectX::SimpleMath::Matrix& matrix);

            /// <summary>
            /// 全サブセットの追加ローカル行列を単位行列へ戻す
            /// </summary>
            void ResetSubsetLocalMatrices();

            void SetBoneMatrices(const std::vector<DirectX::SimpleMath::Matrix>& matrices)
            {
                m_boneMatrices = matrices;
            }
        };
    }  // namespace Component
}  // namespace Game
