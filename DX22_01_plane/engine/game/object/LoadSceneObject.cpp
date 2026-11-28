#include "LoadSceneObject.h"

#include "engine/Material.h"
#include "engine/ShaderType.h"
#include "engine/Sprite.h"
#include "engine/game/component/SpriteRenderer.h"
#include "engine/game/component/Transform.h"
#include "engine/game/core/Layer.h"
#include "engine/system/window/Window.h"

// API
#include "engine/api/ShaderManagerAPI.h"
#include "engine/api/TextureManagerAPI.h"
#include "engine/api/TimerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        LoadSceneObject::LoadSceneObject(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            GameObject(layer, scene),
            m_fadeInTime(0.0f)
        {}

        //=======================================
        //初期化処理
        //=======================================
        void LoadSceneObject::OnAwake()
        {
            GameObject::OnAwake();
            m_pSpriteRenderer = AddComponent<Component::SpriteRenderer>();

            m_pSprite = std::make_unique<Graphics::Assets::Sprite>();
            m_pSprite->Create();
            m_pSprite->GetMaterial()->SetDiffuse({0.0f, 0.0f, 0.0f, 0.0f});

            m_pSpriteRenderer->SetSprite(my::observer_ptr(m_pSprite));
            m_pSpriteRenderer->SetShader(API::Shader().Load(Graphics::Assets::ShaderType::Vertex, "assets/shader/vs/VS_UnlitTexture.hlsl"));
            m_pSpriteRenderer->SetShader(API::Shader().Load(Graphics::Assets::ShaderType::Pixel, "assets/shader/ps/PS_UnlitTexture.hlsl"));
            m_pSpriteRenderer->SetMaterials({m_pSprite->GetMaterial()});
            m_pSpriteRenderer->SetLocalTransform(DSMath::Matrix::CreateTranslation(0.0f, 0.0f, -5.0f));

            auto width  = System::Window::GetWidth();
            auto height = System::Window::GetHeight();
            m_pTransform->SetPosition(0.0f, 0.0f, 0.0f);
            m_pTransform->SetScale(static_cast<float>(width), static_cast<float>(height), 1.0f);

            std::shared_ptr<const Graphics::Assets::TextureAsset> texture = API::Texture().Load("assets/texture/LoadTexture.png");
            if (m_pSprite && texture)
            {
                m_pSprite->SetTexture(std::move(texture));
            }
        }

        //=======================================
        //終了処理
        //=======================================
        void LoadSceneObject::OnDestroy()
        {
            Deactivation();
            GameObject::OnDestroy();
        }

        //=======================================
        //更新処理
        //=======================================
        void LoadSceneObject::Update()
        {
            constexpr float FADE_DURATION = 1.0f;  // フェード時間（秒）

            m_fadeInTime += API::Timer().GetDeltaTime();

            const float alpha = std::clamp(m_fadeInTime / FADE_DURATION, 0.0f, 1.0f);
            m_pSprite->GetMaterial()->SetDiffuse({0.0f, 0.0f, 0.0f, alpha});
        }
    }  // namespace Object
}  // namespace Game