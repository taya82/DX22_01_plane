#pragma once

#include <memory>
#include <my/observer_ptr.h>
#include <string>
#include <unordered_map>

#include "GameObject.h"
#include "engine/common/TypeInfoMacro.h"

namespace Graphics
{
    namespace Assets
    {
        class ShaderAsset;
        class Sprite;
        class TextureAsset;
    }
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
            /// <summary>
            /// UIのスプライトに使用するシェーダーの構造体
            /// </summary>
            struct SpriteShaders
            {
                std::shared_ptr<const Graphics::Assets::ShaderAsset> vertex;
                std::shared_ptr<const Graphics::Assets::ShaderAsset> pixel;
            };

            inline static const std::string DEFAULT_SPRITE = "Default";

        public:
            UIObject(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene, SpriteShaders shaders);
            ~UIObject() override;

            void DivideSprite(int sx, int sy, const std::string& name = DEFAULT_SPRITE);

        public:
            // --- セッター ---

            void SetTexture(std::shared_ptr<const Graphics::Assets::TextureAsset> texture, const std::string& name = DEFAULT_SPRITE);
            void SetFrame(int frame, const std::string& name = DEFAULT_SPRITE);

        protected:
            void OnAwake() override;
            void OnDestroy() override;

            my::observer_ptr<Component::SpriteRenderer> AddSpriteRenderer(const std::string& name);
            [[nodiscard]] my::observer_ptr<Component::SpriteRenderer> FindSpriteRenderer(const std::string& name) const;

        private:
            struct SpriteEntry
            {
                std::unique_ptr<Graphics::Assets::Sprite> sprite;
                my::observer_ptr<Component::SpriteRenderer> renderer;
            };

        private:
            SpriteShaders m_spriteShaders;
            std::unordered_map<std::string, SpriteEntry> m_sprites;
        };
    }  // namespace Object
}  // namespace Game
