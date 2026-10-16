//インクルード=================================================
#include "BackGround.h"

#include "engine/ShaderType.h"
#include "engine/Sprite.h"
#include "engine/game/component/Camera.h"
#include "engine/game/component/SpriteRenderer.h"
#include "engine/game/component/Transform.h"
#include "engine/game/core/Layer.h"
#include "engine/system/window/Window.h"

// API
#include "engine/api/ShaderManagerAPI.h"
#include "engine/api/TextureManagerAPI.h"

namespace Math = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        BackGround::BackGround(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            GameObject(layer, scene)
        {}

        BackGround::~BackGround() = default;

        //=======================================
        //初期化処理
        //=======================================
        void BackGround::OnAwake()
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

            auto width  = System::Window::GetWidth();
            auto height = System::Window::GetHeight();
            m_pTransform->SetPosition(0.0f, 0.0f, 0.0f);
            m_pTransform->SetScale(static_cast<float>(width), static_cast<float>(height), 1.0f);
        }

        //=======================================
        //終了処理
        //=======================================
        void BackGround::OnDestroy()
        {
            Deactivation();
            GameObject::OnDestroy();
        }

        //=======================================
        //更新処理
        //=======================================
        void BackGround::Update()
        {
            GameObject::Update();
        }

        void BackGround::SetTexture(const std::string& texPath)
        {
            std::shared_ptr<const Graphics::Assets::TextureAsset> texture = API::Texture().Load(texPath);

            if (m_pSprite && texture)
            {
                m_pSprite->SetTexture(std::move(texture));
            }
        }
    }  // namespace Object
}  // namespace Game