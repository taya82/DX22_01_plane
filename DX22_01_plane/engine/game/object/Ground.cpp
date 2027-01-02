#include "Ground.h"

#include "Engine/Game/Component/DesertRenderer.h"
#include "Engine/Game/Component/MeshCollider.h"
#include "Engine/Game/Component/Rigidbody.h"
#include "Engine/Game/Component/TireTrackSystem.h"
#include "Engine/Game/Component/Transform.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="layer">レイヤー</param>
        /// <param name="scene">所属しているシーン</param>
        Ground::Ground(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            ModelObject(layer, scene)
        {}

        /// <summary>
        /// 初期化処理
        /// </summary>
        void Ground::OnAwake()
        {
            ModelObject::OnAwake();

            m_pTransform->SetPosition(0.0f, 0.0f, 0.0f);
            m_pTransform->SetScale(0.01f, 0.01f, 0.01f);

            auto rigidbody = AddComponent<Component::Rigidbody>();
            if (!rigidbody)
            {
                return;
            }

            rigidbody->SetUseGravity(false);
            rigidbody->SetKinematic(true);

            // 衝突メッシュはシーンの初期化時に設定する。
            if (auto collider = AddComponent<Component::MeshCollider>())
            {
                collider->SetRestitution(0.0f);
            }
        }

        /// <summary>
        /// タイヤ跡の記録先を作成し、砂地用のレンダラーに渡す。
        /// </summary>
        /// <returns>地形モデルの設定先となるレンダラー</returns>
        my::observer_ptr<Component::MeshRenderer> Ground::AddModelRenderer()
        {
            const auto trackSystem = AddComponent<Component::TireTrackSystem>();
            auto renderer          = AddComponent<Component::DesertRenderer>(trackSystem);
            if (renderer)
            {
                renderer->SetCastShadow(false);
            }
            return renderer.get();
        }
    }  // namespace Object
}  // namespace Game
