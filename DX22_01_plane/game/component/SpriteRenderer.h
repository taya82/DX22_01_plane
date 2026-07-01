#pragma once

#include <my/observer_ptr.h>
#include <my/type_info.h>

#include "Renderer.h"

namespace Graphics
{
    namespace Assets
    {
        class Sprite;
    }
}  // namespace Graphics

namespace Game
{
    namespace Component
    {
        class Transform;

        /// <summary>
        /// <para>スプライトを描画するコンポーネント</para>
        /// <para>分割数・表示するフレームの制御が出来る</para>
        /// </summary>
        class SpriteRenderer : public Renderer
        {
        private:
            // スプライト情報
            my::observer_ptr<const Graphics::Assets::Sprite> m_pSprite;

            // 表示するフレーム
            int m_frame;

        private:
            void BeforeDraw();
            void UpdateUVCoord();

        public:
            // クラスごとの型情報
            static inline const my::type_info s_typeInfo {&Renderer::s_typeInfo};

        public:
            SpriteRenderer();

            void Initialize() override;
            void Draw() override;

        public:
            // --- ゲッター ---

            [[nodiscard]] auto typeInfo() const -> const my::type_info& override
            {
                return SpriteRenderer::s_typeInfo;
            }

            // --- セッター ---

            void SetSprite(my::observer_ptr<const Graphics::Assets::Sprite> sprite);

            void SetColor(float r, float g, float b, float a);

            void SetFrame(int frame)
            {
                m_frame = frame;
            }
        };
    }  // namespace Component
}  // namespace Game