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

            [[nodiscard]] std::optional<std::size_t> FindSubsetIndex(std::string_view meshName) const;
            [[nodiscard]] std::vector<std::size_t> FindSubsetIndices(std::string_view meshName) const;

            void ResetSubsetLocalMatrices();

        public:
            // --- セッター ---

            void SetMesh(std::shared_ptr<const Graphics::Assets::MeshAsset> mesh);

            [[nodiscard]] bool SetSubsetLocalMatrix(std::size_t subsetIndex, const DirectX::SimpleMath::Matrix& matrix);

            [[nodiscard]] bool SetSubsetLocalMatrix(std::string_view meshName,
                                                    const DirectX::SimpleMath::Matrix& matrix);

            void SetBoneMatrices(const std::vector<DirectX::SimpleMath::Matrix>& matrices)
            {
                m_boneMatrices = matrices;
            }
        };
    }  // namespace Component
}  // namespace Game
