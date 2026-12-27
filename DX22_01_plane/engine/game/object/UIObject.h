#pragma once

#include <memory>
#include <my/observer_ptr.h>
#include <string>
#include <unordered_map>

#include "Engine/Common/TypeInfoMacro.h"
#include "GameObject.h"

namespace Graphics
{
    namespace Assets
    {
        class ShaderAsset;
        class Sprite;
        class TextureAsset;
    }  // namespace Assets
}  // namespace Graphics

namespace Game
{
    namespace Component
    {
        class SpriteRenderer;
    }

    namespace Object
    {
        class UIObject : public GameObject
        {
            TYPE_INFO(UIObject, &GameObject::s_typeInfo);

        public:
            inline static const std::string DEFAULT_SPRITE = "Default";

        public:
            UIObject(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);
            ~UIObject() override;

            void DivideSprite(int sx, int sy, const std::string& name = DEFAULT_SPRITE);

        public:
            // --- セッター ---

            void SetShaders(const std::shared_ptr<const Graphics::Assets::ShaderAsset>& vertexShader,
                            const std::shared_ptr<const Graphics::Assets::ShaderAsset>& pixelShader);
            void SetTexture(std::shared_ptr<const Graphics::Assets::TextureAsset> texture, const std::string& name = DEFAULT_SPRITE);
            void SetFrame(int frame, const std::string& name = DEFAULT_SPRITE);

        protected:
            void OnAwake() override;
            void OnDestroy() override;

            my::observer_ptr<Component::SpriteRenderer> AddSpriteRenderer(const std::string& name);
            [[nodiscard]] my::observer_ptr<Component::SpriteRenderer> FindSpriteRenderer(const std::string& name) const;

        private:
            /// <summary>
            /// スプライトとレンダラーをまとめた構造体
            /// </summary>
            struct SpriteEntry
            {
                std::unique_ptr<Graphics::Assets::Sprite> pSprite;
                my::observer_ptr<Component::SpriteRenderer> pRenderer;
            };

        private:
            std::unordered_map<std::string, SpriteEntry> m_sprites;
        };
    }  // namespace Object
}  // namespace Game
