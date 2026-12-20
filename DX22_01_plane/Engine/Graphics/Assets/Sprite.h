#pragma once

#include <memory>
#include <my/observer_ptr.h>
#include <vector>

#include "Engine/Graphics/Resources/MeshBuffer.h"

namespace Graphics
{
    namespace Assets
    {
        class Material;
        class ShaderAsset;
        class TextureAsset;

        /// <summary>
        /// スプライトを表現するクラス
        /// </summary>
        class Sprite
        {
        public:
            Sprite();
            ~Sprite();

            void Create();

            void DivideSprite(int sx, int sy);

            void BindBuffer() const
            {
                m_meshBuffer.Bind();
            }

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetMaterial(this auto& self)
            {
                return self.m_pMaterial;
            }

            [[nodiscard]] auto GetSplitX() const -> int
            {
                return m_splitX;
            }

            [[nodiscard]] auto GetSplitY() const -> int
            {
                return m_splitY;
            }

            [[nodiscard]] auto GetBufferDesc() const -> const Resources::MeshBuffer::Description&
            {
                return m_meshBuffer.GetDesc();
            }

            // --- セッター ---
            void SetTexture(std::shared_ptr<const TextureAsset> texture);

        private:
            // メッシュ・マテリアル
            Resources::MeshBuffer m_meshBuffer;
            std::shared_ptr<Material> m_pMaterial;

            //テクスチャが縦横に何分割されているか
            int m_splitX;
            int m_splitY;
        };
    }  // namespace Assets
}  // namespace Graphics