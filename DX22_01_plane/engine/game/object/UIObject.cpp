//インクルード=================================================
#include "UIObject.h"

#include <utility>

#include "Engine/Game/Component/SpriteRenderer.h"
#include "Engine/Graphics/Assets/Sprite.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="layer">レイヤー</param>
        /// <param name="scene">所属シーン</param>
        UIObject::UIObject(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            GameObject(layer, scene)
        {}

        /// <summary>
        /// デストラクタ
        /// </summary>
        UIObject::~UIObject() = default;

        /// <summary>
        /// 初期化処理
        /// </summary>
        void UIObject::OnAwake()
        {
            GameObject::OnAwake();

            AddSpriteRenderer(DEFAULT_SPRITE);
        }

        /// <summary>
        /// 終了処理
        /// </summary>
        void UIObject::OnDestroy()
        {
            Deactivation();
            GameObject::OnDestroy();
        }

        /// <summary>
        /// スプライトを分割する
        /// </summary>
        /// <param name="sx">X方向の分割数</param>
        /// <param name="sy">Y方向の分割数</param>
        void UIObject::DivideSprite(int sx, int sy, const std::string& name)
        {
            if (auto it = m_sprites.find(name); it != m_sprites.end())
            {
                it->second.pSprite->DivideSprite(sx, sy);
            }
        }

        /// <summary>
        /// OnAwakeで追加した全スプライトにシーン共通のシェーダーを設定する
        /// </summary>
        /// <param name="vertexShader">頂点シェーダー</param>
        /// <param name="pixelShader">ピクセルシェーダー</param>
        void UIObject::SetShaders(const std::shared_ptr<const Graphics::Assets::ShaderAsset>& vertexShader,
                                  const std::shared_ptr<const Graphics::Assets::ShaderAsset>& pixelShader)
        {
            for (const auto& [name, entry] : m_sprites)
            {
                entry.pRenderer->SetShader(vertexShader);
                entry.pRenderer->SetShader(pixelShader);
            }
        }

        /// <summary>
        /// テクスチャを設定する
        /// </summary>
        void UIObject::SetTexture(std::shared_ptr<const Graphics::Assets::TextureAsset> texture, const std::string& name)
        {
            if (auto it = m_sprites.find(name); it != m_sprites.end())
            {
                it->second.pSprite->SetTexture(std::move(texture));
            }
        }

        /// <summary>
        /// フレームを設定する
        /// </summary>
        /// <param name="frame">フレーム数</param>
        void UIObject::SetFrame(int frame, const std::string& name)
        {
            if (auto renderer = FindSpriteRenderer(name))
            {
                renderer->SetFrame(frame);
            }
        }

        /// <summary>
        /// スプライトレンダラーを追加する
        /// </summary>
        /// <param name="name">スプライトの名前</param>
        /// <returns>スプライトレンダラー</returns>
        my::observer_ptr<Component::SpriteRenderer> UIObject::AddSpriteRenderer(const std::string& name)
        {
            if (auto existing = FindSpriteRenderer(name))
            {
                return existing;
            }

            auto sprite = std::make_unique<Graphics::Assets::Sprite>();
            sprite->Create();

            auto renderer = AddComponent<Component::SpriteRenderer>();
            if (!renderer)
            {
                return nullptr;
            }

            auto& entry = m_sprites.emplace(name, SpriteEntry {std::move(sprite), renderer}).first->second;

            renderer->SetSprite(my::observer_ptr(entry.pSprite));
            renderer->SetMaterials({entry.pSprite->GetMaterial()});

            return renderer;
        }

        /// <summary>
        /// スプライトレンダラーを検索する
        /// </summary>
        /// <param name="name">スプライトの名前</param>
        /// <returns>スプライトレンダラー</returns>
        my::observer_ptr<Component::SpriteRenderer> UIObject::FindSpriteRenderer(const std::string& name) const
        {
            const auto it = m_sprites.find(name);
            return it != m_sprites.end() ? it->second.pRenderer : nullptr;
        }
    }  // namespace Object
}  // namespace Game
