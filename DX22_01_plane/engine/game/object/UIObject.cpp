//インクルード=================================================
#include "UIObject.h"

#include <utility>

#include "Engine/Graphics/Assets/AssetLoader.h"
#include "Engine/Graphics/Assets/ShaderType.h"
#include "Engine/Graphics/Assets/Sprite.h"
#include "engine/game/component/Camera.h"
#include "engine/game/component/SpriteRenderer.h"
#include "engine/game/component/Transform.h"
#include "engine/game/core/Layer.h"

namespace Math = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        namespace
        {
            const std::string VS_UNLIT = "assets/shader/vs/VS_UnlitTexture.hlsl";
            const std::string PS_UNLIT = "assets/shader/ps/PS_UnlitTexture.hlsl";
        }  // namespace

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
                it->second.sprite->DivideSprite(sx, sy);
            }
        }

        /// <summary>
        /// テクスチャを設定する
        /// </summary>
        void UIObject::SetTexture(std::shared_ptr<const Graphics::Assets::TextureAsset> texture, const std::string& name)
        {
            if (auto it = m_sprites.find(name); it != m_sprites.end())
            {
                it->second.sprite->SetTexture(std::move(texture));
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

            using Graphics::Assets::ShaderType;
            auto vertexShader = Graphics::Assets::LoadShader(ShaderType::Vertex, VS_UNLIT);
            auto pixelShader  = Graphics::Assets::LoadShader(ShaderType::Pixel, PS_UNLIT);
            if (!vertexShader || !pixelShader)
            {
                return nullptr;
            }

            auto sprite = std::make_unique<Graphics::Assets::Sprite>();
            sprite->Create();

            auto renderer = AddComponent<Component::SpriteRenderer>();
            if (!renderer)
            {
                return nullptr;
            }

            auto& entry = m_sprites.emplace(name, SpriteEntry {std::move(sprite), renderer}).first->second;

            renderer->SetSprite(my::observer_ptr(entry.sprite));
            renderer->SetShader(std::move(vertexShader));
            renderer->SetShader(std::move(pixelShader));
            renderer->SetMaterials({entry.sprite->GetMaterial()});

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
            return it != m_sprites.end() ? it->second.renderer : nullptr;
        }
    }  // namespace Object
}  // namespace Game
