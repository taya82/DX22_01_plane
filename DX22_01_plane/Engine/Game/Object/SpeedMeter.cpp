//インクルード=================================================
#include "SpeedMeter.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "Car.h"
#include "engine/game/component/SpriteRenderer.h"
#include "engine/game/component/Transform.h"
#include "engine/system/window/Window.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        namespace
        {
            const std::string NEEDLE = "Needle";
        }

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="layer">レイヤー</param>
        /// <param name="scene">所属シーン</param>
        SpeedMeter::SpeedMeter(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene, SpriteShaders shaders) :
            UIObject(layer, scene, std::move(shaders))
        {}

        /// <summary>
        /// 初期化処理
        /// </summary>
        void SpeedMeter::OnAwake()
        {
            UIObject::OnAwake();

            m_needleRenderer = AddSpriteRenderer(NEEDLE);

            UpdateSprites();
        }

        /// <summary>
        /// スピードメーターの針の位置を更新する
        /// </summary>
        void SpeedMeter::Update()
        {
            UIObject::Update();
            UpdateSprites();
        }

        /// <summary>
        /// スピードメーターのテクスチャを設定する
        /// </summary>
        /// <param name="base">ベースのテクスチャ</param>
        /// <param name="needle">針のテクスチャ</param>
        void SpeedMeter::SetTextures(std::shared_ptr<const Graphics::Assets::TextureAsset> base,
                                     std::shared_ptr<const Graphics::Assets::TextureAsset> needle)
        {
            SetTexture(std::move(base), DEFAULT_SPRITE);
            SetTexture(std::move(needle), NEEDLE);
        }

        /// <summary>
        /// ターゲットの車を設定する
        /// </summary>
        /// <param name="car">設定する車</param>
        void SpeedMeter::SetTarget(my::observer_ptr<Car> car)
        {
            m_pCar = car;
        }

        /// <summary>
        /// スピードメーターの針の位置を更新する内部関数
        /// </summary>
        void SpeedMeter::UpdateSprites()
        {
            const float width  = static_cast<float>(System::Window::GetWidth());
            const float height = static_cast<float>(System::Window::GetHeight());
            const float scale  = (std::min)(width / 1280.0f, height / 720.0f);
            const float size   = 256.0f * scale;
            const float inset  = size * 0.5f + 12.0f * scale;
            const float x      = width * 0.5f - inset;
            const float y      = -height * 0.5f + inset;

            m_pTransform->SetPosition(x, y, 0.0f);
            m_pTransform->SetScale(size, size, 1.0f);
            if (!m_needleRenderer)
            {
                return;
            }

            const float speedKmh = m_pCar ? m_pCar->CalculatePlanarSpeedMps() * 3.6f : 0.0f;
            const float fraction = std::isfinite(speedKmh) ? std::clamp(speedKmh / 240.0f, 0.0f, 1.0f) : 0.0f;

            // 盤面の0は右下45度。素材の針は右下3.5度を向き、UI座標の時計回りは負のZ回転。
            const float angle = DirectX::XMConvertToRadians(3.5f - (45.0f + fraction * 270.0f));
            m_needleRenderer->SetLocalTransform(DSMath::Matrix::CreateRotationZ(angle) * DSMath::Matrix::CreateTranslation(0.0f, 0.0f, -0.1f));
        }
    }  // namespace Object
}  // namespace Game
