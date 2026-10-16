#pragma once

#include <my/observer_ptr.h>

#include "Renderer.h"
#include "engine/common/TypeInfoMacro.h"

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
            TYPE_INFO(SpriteRenderer, &Renderer::s_typeInfo);

        public:
            SpriteRenderer(Game::Object::GameObject& owner);

            void Draw() override;

        public:
            // --- セッター ---

            void SetSprite(my::observer_ptr<const Graphics::Assets::Sprite> sprite)
            {
                if (sprite)
                {
                    m_pSprite = sprite;
                }
            }

            void SetColor(float r, float g, float b, float a) {}

            void SetFrame(int frame)
            {
                m_frame = frame;
            }

        protected:
            void OnAwake() override;

        private:
            // スプライト情報
            my::observer_ptr<const Graphics::Assets::Sprite> m_pSprite;

            // 表示するフレーム
            int m_frame;

        private:
            void BeforeDraw();
            void UpdateUVCoord();
        };
    }  // namespace Component
}  // namespace Game