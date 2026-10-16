//インクルード=================================================
#include "UIObject.h"

#include "engine/ShaderType.h"
#include "engine/Sprite.h"
#include "engine/game/component/Camera.h"
#include "engine/game/component/SpriteRenderer.h"
#include "engine/game/component/Transform.h"
#include "engine/game/core/Layer.h"

// API
#include "engine/api/ShaderManagerAPI.h"
#include "engine/api/TextureManagerAPI.h"

namespace Math = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        UIObject::UIObject(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            GameObject(layer, scene),
            m_pSpriteRenderer(nullptr)
        {}

        UIObject::~UIObject() = default;

        //=======================================
        //初期化処理
        //=======================================
        void UIObject::OnAwake()
        {
            GameObject::OnAwake();

            m_pSpriteRenderer = AddComponent<Component::SpriteRenderer>();

            m_pSprite = std::make_unique<Graphics::Assets::Sprite>();
            m_pSprite->Create();

            m_pSpriteRenderer->SetSprite(my::observer_ptr(m_pSprite));
            m_pSpriteRenderer->SetShader(
                API::Shader().Load(Graphics::Assets::ShaderType::Vertex, "assets/shader/vs/VS_UnlitTexture.hlsl"));
            m_pSpriteRenderer->SetShader(
                API::Shader().Load(Graphics::Assets::ShaderType::Pixel, "assets/shader/ps/PS_UnlitTexture.hlsl"));
            m_pSpriteRenderer->SetMaterials({m_pSprite->GetMaterial()});
        }

        //=======================================
        //終了処理
        //=======================================
        void UIObject::OnDestroy()
        {
            Deactivation();
            GameObject::OnDestroy();
        }

        //=======================================
        //更新処理
        //=======================================
        void UIObject::Update()
        {
            GameObject::Update();
        }

        void UIObject::SetTexture(const std::string& texPath)
        {
            std::shared_ptr<const Graphics::Assets::TextureAsset> texture = API::Texture().Load(texPath);

            if (m_pSprite && texture)
            {
                m_pSprite->SetTexture(std::move(texture));
            }
        }

        void UIObject::SetFrame(int frame)
        {
            m_pSpriteRenderer->SetFrame(frame);
        }

        void UIObject::DivideSprite(int sx, int sy)
        {
            if (m_pSprite)
            {
                m_pSprite->DivideSprite(sx, sy);
            }
        }
    }  // namespace Object
}  // namespace Game