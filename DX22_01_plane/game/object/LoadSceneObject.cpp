#include "LoadSceneObject.h"

#include "ShaderType.h"
#include "Sprite.h"
#include "game/component/SpriteRenderer.h"
#include "game/component/Transform.h"
#include "game/core/Layer.h"
#include "system/Window.h"

// API
#include "api/ShaderManagerAPI.h"
#include "api/TextureManagerAPI.h"

namespace Math = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        LoadSceneObject::LoadSceneObject(Core::Layer layer) :
            GameObject(layer)
        {}

        LoadSceneObject::~LoadSceneObject() = default;

        //=======================================
        //初期化処理
        //=======================================
        void LoadSceneObject::Initialize()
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

            auto width  = System::Window::width();
            auto height = System::Window::height();
            m_pTransform->SetPosition(0.0f, 0.0f, 0.0f);
            m_pTransform->SetScale(static_cast<float>(width), static_cast<float>(height), 1.0f);

            std::shared_ptr<const Graphics::Assets::TextureAsset> texture =
                API::Texture().Load("assets/texture/LoadTexture.png");
            if (m_pSprite && texture)
            {
                m_pSprite->SetTexture(std::move(texture));
            }
        }

        //=======================================
        //終了処理
        //=======================================
        void LoadSceneObject::Finalize()
        {
            GameObject::Finalize();
        }

        //=======================================
        //更新処理
        //=======================================
        void LoadSceneObject::Update()
        {
            GameObject::Update();
        }
    }  // namespace Object
}  // namespace Game