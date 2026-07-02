//インクルード=================================================
#include "GameObject.h"

#include "game/component/Component.h"
#include "game/component/Transform.h"
#include "game/core/Layer.h"

namespace Comp = Game::Component;

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        GameObject::GameObject(Core::Layer layer) :
            m_layer(layer),
            m_pTransform(nullptr)
        {}

        /// <summary>
        /// デストラクタ
        /// </summary>
        GameObject::~GameObject()
        {
            Finalize();
        }

        /// <summary>
        /// トランスフォームコンポーネントを追加する
        /// </summary>
        void GameObject::Initialize()
        {
            // トランスフォーム
            m_pTransform = AddComponent<Comp::Transform>();
        }

        /// <summary>
        /// 全てのコンポーネントを削除する
        /// </summary>
        void GameObject::Finalize()
        {
            RemoveAllComponents();
        }

        /// <summary>
        /// 全てのコンポーネントの有効にする
        /// </summary>
        void GameObject::OnEnable()
        {
            for (auto& comp : m_components)
            {
                comp->RefreshActiveInHierarchy();
            }
        }

        /// <summary>
        /// 全てのコンポーネントを無効にする
        /// </summary>
        void GameObject::OnDisable()
        {
            for (auto& comp : m_components)
            {
                comp->RefreshActiveInHierarchy();
            }
        }

        /// <summary>
        /// 全てのコンポーネントのUpdateを呼び出す
        /// </summary>
        void GameObject::Update()
        {
            for (auto& comp : m_components)
            {
                if (comp->IsActiveInHierarchy())
                {
                    comp->Update();
                }
            }
        }

        /// <summary>
        /// 全てのコンポーネントのLateUpdateを呼び出す
        /// </summary>
        void GameObject::LateUpdate()
        {
            for (auto& comp : m_components)
            {
                if (comp->IsActiveInHierarchy())
                {
                    comp->LateUpdate();
                }
            }
        }

        /// <summary>
        /// 全てのコンポーネントのFixedUpdateを呼び出す
        /// </summary>
        void GameObject::FixedUpdate()
        {
            for (auto& comp : m_components)
            {
                if (comp->IsActiveInHierarchy())
                {
                    comp->FixedUpdate();
                }
            }
        }

        /// <summary>
        /// 特定のコンポーネントを削除する
        /// </summary>
        /// <param name="target">削除するコンポーネント</param>
        void GameObject::RemoveComponent(my::observer_ptr<Comp::Component> target)
        {
            if (!target)
            {
                return;
            }

            if (m_pTransform == target)
            {
                m_pTransform.reset();
            }

            std::erase_if(m_components,
                          [&](const std::unique_ptr<Comp::Component>& component)
                          {
                              if (component.get() == target)
                              {
                                  target->Deactivation();
                                  target->Finalize();

                                  return true;
                              }

                              return false;
                          });
        }

        /// <summary>
        /// 全てのコンポーネントを削除する
        /// </summary>
        void GameObject::RemoveAllComponents()
        {
            for (auto it = m_components.rbegin(); it != m_components.rend(); ++it)
            {
                (*it)->Deactivation();
                (*it)->Finalize();
            }

            m_components.clear();
            m_pTransform.reset();
        }
    }  // namespace Object
}  // namespace Game