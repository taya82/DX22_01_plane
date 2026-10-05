//インクルード=================================================
#include "GameObject.h"

#include "engine/game/component/Component.h"
#include "engine/game/component/Transform.h"
#include "engine/game/core/Layer.h"
#include "engine/game/scene/GameScene.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="layer">レイヤー</param>
        /// <param name="scene">所属しているシーン</param>
        GameObject::GameObject(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            Core::Behaviour(scene),
            m_layer(layer),
            m_pGameScene(scene),
            m_isInScene(false)
        {}

        /// <summary>
        /// 所属シーンを参照できる間にコンポーネントを破棄する
        /// </summary>
        GameObject::~GameObject()
        {
            // Finalizeを経由しない破棄でも、コンポーネントがシーンから登録解除できるようにする。
            m_components.clear();
        }

        /// <summary>
        /// トランスフォームコンポーネントを追加する
        /// </summary>
        void GameObject::Initialize()
        {
            // トランスフォーム
            m_pTransform = AddComponent<Component::Transform>();
        }

        /// <summary>
        /// 全てのコンポーネントを削除する
        /// </summary>
        void GameObject::Finalize()
        {
            m_isInScene = false;

            for (auto it = m_components.rbegin(); it != m_components.rend(); ++it)
            {
                (*it)->Deactivation();
                (*it)->Finalize();
            }

            m_components.clear();
            m_pTransform.reset();
            m_pGameScene.reset();
            DetachFromScene();
        }

        /// <summary>
        /// 全てのコンポーネントのUpdateを呼び出す
        /// </summary>
        void GameObject::Update()
        {
            for (auto& comp : m_components)
            {
                if (comp->IsExistence() && comp->IsActiveInHierarchy())
                {
                    comp->Update();
                }
            }

            DeleteInvalidComponents();
        }

        /// <summary>
        /// 全てのコンポーネントのLateUpdateを呼び出す
        /// </summary>
        void GameObject::LateUpdate()
        {
            for (auto& comp : m_components)
            {
                if (comp->IsExistence() && comp->IsActiveInHierarchy())
                {
                    comp->LateUpdate();
                }
            }

            DeleteInvalidComponents();
        }

        /// <summary>
        /// 全てのコンポーネントのFixedUpdateを呼び出す
        /// </summary>
        void GameObject::FixedUpdate()
        {
            for (auto& comp : m_components)
            {
                if (comp->IsExistence() && comp->IsActiveInHierarchy())
                {
                    comp->FixedUpdate();
                }
            }

            DeleteInvalidComponents();
        }

        /// <summary>
        /// 所有する全コンポーネントの実行可能状態を再計算する内部関数
        /// </summary>
        void GameObject::OnEnable()
        {
            for (auto& comp : m_components)
            {
                comp->RefreshActiveInHierarchy();
            }
        }

        /// <summary>
        /// 所有する全コンポーネントの実行可能状態を再計算する内部関数
        /// </summary>
        void GameObject::OnDisable()
        {
            for (auto& comp : m_components)
            {
                comp->RefreshActiveInHierarchy();
            }
        }

        /// <summary>
        /// 削除予約されたコンポーネントを削除する内部関数
        /// </summary>
        void GameObject::DeleteInvalidComponents()
        {
            std::erase_if(m_components,
                          [&](const std::unique_ptr<Component::Component>& component)
                          {
                              if (!component || !component->IsExistence())
                              {
                                  if (component)
                                  {
                                      if (m_pTransform == component.get())
                                      {
                                          m_pTransform.reset();
                                      }

                                      component->Deactivation();
                                      component->Finalize();
                                  }

                                  return true;
                              }

                              return false;
                          });
        }
    }  // namespace Object
}  // namespace Game
