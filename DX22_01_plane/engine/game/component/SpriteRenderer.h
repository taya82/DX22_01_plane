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

            void SetFrame(int frame)
            {
                m_frame = frame;
            }

            void SetColor(float r, float g, float b, float a) {}

            void SetLocalTransform(const DirectX::SimpleMath::Matrix& transform);

        protected:
            void OnAwake() override;

        private:
            // スプライト情報
            my::observer_ptr<const Graphics::Assets::Sprite> m_pSprite;

            // 表示するフレーム
            int m_frame;
            DirectX::SimpleMath::Matrix m_localTransform;

        private:
            void BeforeDraw();
            void UpdateUVCoord();
        };
    }  // namespace Component
}  // namespace Game