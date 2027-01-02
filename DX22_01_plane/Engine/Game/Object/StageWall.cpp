//インクルード=================================================
#include "StageWall.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Game/Component/BoxCollider.h"
#include "Engine/Game/Component/Rigidbody.h"
#include "Engine/Game/Component/SpriteRenderer.h"
#include "Engine/Game/Component/Transform.h"
#include "Engine/Graphics/Assets/Material.h"

// API
#include "Engine/API/TimerAPI.h"

namespace Game
{
    namespace Object
    {
        namespace
        {
            constexpr float THICKNESS        = 5.0f;    // マップの外側に設ける当たり判定の厚さ [m]
            constexpr float NEAR_DISTANCE    = 20.0f;   // 壁が最も濃くなる距離 [m]
            constexpr float VISIBLE_DISTANCE = 120.0f;  // 壁が見え始める距離 [m]
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="layer">レイヤー</param>
        /// <param name="scene">所属しているシーン</param>
        /// <param name="placement">壁の配置情報</param>
        /// <param name="target">表示距離の基準となる車のトランスフォーム</param>
        StageWall::StageWall(Core::Layer layer,
                             my::observer_ptr<Scene::GameScene> scene,
                             const Placement& placement,
                             my::observer_ptr<Component::Transform> target) :
            GameObject(layer, scene),
            m_placement(placement),
            m_target(target)
        {}

        /// <summary>
        /// 固定したボックスの内側の面に半透明のスプライトを配置する
        /// </summary>
        void StageWall::OnAwake()
        {
            GameObject::OnAwake();
            m_pTransform->SetPosition(m_placement.center);
            m_pTransform->SetRotation(0.0f, m_placement.yaw, 0.0f);

            auto rigidbody = AddComponent<Component::Rigidbody>();
            if (!rigidbody)
            {
                throw std::runtime_error("Failed to initialize stage wall rigidbody");
            }
            rigidbody->SetUseGravity(false);
            rigidbody->SetKinematic(true);

            auto collider = AddComponent<Component::BoxCollider>();
            if (!collider)
            {
                throw std::runtime_error("Failed to initialize stage wall collider");
            }
            // 角で隣の壁と当たり判定を重ね、描画面は角までに留める。
            const float width  = m_placement.width;
            const float height = m_placement.height;
            collider->SetSize({width + THICKNESS * 2.0f, height, THICKNESS});
            collider->SetCenterOffset({0.0f, 0.0f, THICKNESS * 0.5f});
            collider->SetStaticFriction(0.1f);
            collider->SetDynamicFriction(0.1f);
            collider->SetRestitution(0.0f);

            m_sprite.Create();
            m_renderer = AddComponent<Component::SpriteRenderer>();
            if (!m_renderer || !m_sprite.GetMaterial())
            {
                throw std::runtime_error("Failed to initialize stage wall renderer");
            }
            m_renderer->SetSprite(&m_sprite);
            m_renderer->SetMaterials({m_sprite.GetMaterial()});
            m_renderer->SetRenderSettings({.depthReadOnly = true, .doubleSided = true});
            m_renderer->SetLocalTransform(Common::Math::Matrix::CreateScale(width, height, 1.0f));
            // UVを壁の中心からの距離 [m] に変換し、壁の大きさによらず縞の間隔を揃える。
            m_renderer->SetUVRect(-width * 0.5f, height * 0.5f, width, -height);
            m_renderer->SetColor(0.08f, 0.86f, 1.0f, 0.65f);
            m_sprite.GetMaterial()->SetAmbient({NEAR_DISTANCE, VISIBLE_DISTANCE, 0.0f, 0.0f});
            m_renderer->Deactivation();
        }

        /// <summary>
        /// 車から壁までの水平距離で描画だけを切り替え、壁のローカル座標で車の位置を渡す
        /// </summary>
        void StageWall::LateUpdate()
        {
            GameObject::LateUpdate();
            if (!m_target)
            {
                m_renderer->Deactivation();
                return;
            }

            const auto offset = m_target->GetPosition() - m_pTransform->GetPosition();
            const float x     = offset.Dot(m_pTransform->GetRight());
            const float z     = offset.Dot(m_pTransform->GetForward());
            const float dx    = (std::max)(std::abs(x) - m_placement.width * 0.5f, 0.0f);
            if (dx * dx + z * z >= VISIBLE_DISTANCE * VISIBLE_DISTANCE)
            {
                m_renderer->Deactivation();
                return;
            }

            m_sprite.GetMaterial()->SetEmission({x, offset.y, z, static_cast<float>(API::Timer().GetTotalTime())});
            m_renderer->Activation();
        }
    }  // namespace Object
}  // namespace Game
