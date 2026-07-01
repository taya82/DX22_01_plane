//インクルード=================================================
#include "UIObject.h"

#include "ShaderType.h"
#include "Sprite.h"
#include "game/component/Camera.h"
#include "game/component/SpriteRenderer.h"
#include "game/component/Transform.h"
#include "game/core/Layer.h"

// API
#include "api/ShaderManagerAPI.h"
#include "api/TextureManagerAPI.h"

namespace Math = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        UIObject::UIObject(Core::Layer layer) :
            GameObject(layer),
            m_pSpriteRenderer(nullptr)
        {}

        UIObject::~UIObject() = default;

        //=======================================
        //初期化処理
        //=======================================
        void UIObject::Initialize()
        {
            GameObject::Initialize();

            m_pSpriteRenderer = AddComponent<Component::SpriteRenderer>();

            m_pSprite = std::make_unique<Graphics::Assets::Sprite>();
            m_pSprite->Create();

            m_pSpriteRenderer->SetSprite(my::observer_ptr(m_pSprite));
            m_pSpriteRenderer->SetShader(
                API::Shader().Load(Graphics::Assets::ShaderType::Vertex, "shader/VS_UnlitTexture.hlsl"));
            m_pSpriteRenderer->SetShader(
                API::Shader().Load(Graphics::Assets::ShaderType::Pixel, "shader/PS_UnlitTexture.hlsl"));
            m_pSpriteRenderer->SetMaterials({m_pSprite->material()});
        }

        //=======================================
        //終了処理
        //=======================================
        void UIObject::Finalize()
        {
            GameObject::Finalize();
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