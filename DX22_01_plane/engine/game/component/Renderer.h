#pragma once

#include <memory>
#include <my/observer_ptr.h>

#include "Component.h"
#include "engine/common/TypeInfoMacro.h"
#include "engine/game/math/Bounds.h"

namespace Graphics
{
    namespace Assets
    {
        class ShaderAsset;
        class Material;
        enum class ShaderType;
    }  // namespace Assets
}  // namespace Graphics

namespace Game
{
    namespace Component
    {
        class Transform;

        /// <summary>
        /// <para>描画コンポーネントの基底クラス</para>
        /// <para>描画に必要な機能を定義する</para>
        /// </summary>
        class Renderer : public Component
        {
            TYPE_INFO(Renderer, &Component::s_typeInfo);

        public:
            void Initialize() override;
            virtual void Draw() = 0;

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetBounds() const -> Game::Math::Bounds
            {
                return CalculateWorldBounds();
            }

            // --- セッター ---

            void SetShader(std::shared_ptr<const Graphics::Assets::ShaderAsset> shader)
            {
                if (shader)
                {
                    m_shaders.emplace_back(shader);
                }
            }

            void SetMaterials(const std::vector<std::shared_ptr<const Graphics::Assets::Material>>& materials)
            {
                m_materials = materials;
            }

            void SetUVMatrix(const DirectX::SimpleMath::Matrix& uvMatrix)
            {
                m_uvMatrix = uvMatrix;
            }

        protected:
            // マテリアル情報
            std::vector<std::shared_ptr<const Graphics::Assets::Material>> m_materials;
            // シェーダー情報
            std::vector<std::shared_ptr<const Graphics::Assets::ShaderAsset>> m_shaders;

            // UV変換行列
            DirectX::SimpleMath::Matrix m_uvMatrix;

            // Boundsのキャッシュ
            // 派生クラスで計算する
            Game::Math::Bounds m_localBounds;

            // トランスフォーム
            my::observer_ptr<Transform> m_pTransform;

        private:
            Game::Math::Bounds CalculateWorldBounds() const;
        };
    }  // namespace Component
}  // namespace Game