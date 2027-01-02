#pragma once

#include <my/observer_ptr.h>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Common/TypeInfoMacro.h"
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
            TYPE_INFO(SpriteRenderer, &Renderer::s_typeInfo);

        public:
            SpriteRenderer(Game::Object::GameObject& owner);

            void Draw(const System::Scene::RenderCamera& camera) override;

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
                m_frame = frame < 0 ? 0 : frame;
            }

            // 正規化UVで指定した矩形を描画する。SetFrameで等分割のコマ表示に戻る。
            void SetUVRect(float u, float v, float width, float height);

            void SetColor(float r, float g, float b, float a);

            void SetLocalTransform(const Common::Math::Matrix& transform);

        protected:
            void OnAwake() override;

        private:
            // スプライト情報
            my::observer_ptr<const Graphics::Assets::Sprite> m_pSprite;

            // 表示するフレーム。負値はSetUVRectで指定した矩形を使う。
            int m_frame;
            Common::Math::Matrix m_localTransform;

        private:
            void BeforeDraw();
            void UpdateUVCoord();
        };
    }  // namespace Component
}  // namespace Game
