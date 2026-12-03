//インクルード=================================================
#include "GameObject.h"

#include "Engine/Game/Component/Transform.h"
#include "Engine/Game/Core/Layer.h"
#include "Engine/Game/Scene/GameScene.h"
#include "GameObjectContainer.h"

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
            System::Object::Behaviour(scene),
            m_layer(layer),
            m_pGameScene(scene),
            m_isInScene(false)
        {}

        /// <summary>
        /// ゲームオブジェクトコンテナからの参照を解除する
        /// </summary>
        GameObject::~GameObject()
        {
            if (m_pGameScene)
            {
                m_pGameScene->GetContainer().DetachGameObject(this);
            }
        }

        /// <summary>
        /// トランスフォームコンポーネントを追加する
        /// </summary>
        void GameObject::OnAwake()
        {
            // トランスフォーム
            m_pTransform = AddComponent<Component::Transform>();
        }

        /// <summary>
        /// 自身の終了処理後、アタッチされたComponentを破棄する
        /// </summary>
        void GameObject::OnDestroy()
        {
            Deactivation();
            m_isInScene = false;

            // 追加順の逆に破棄し、最初に追加されたTransformを最後まで残す。
            while (!m_components.empty())
            {
                const auto component = m_components.back();
                DestroyNow(component);
            }
        }

        /// <summary>
        /// 自身を有効にし、所有するコンポーネントへ状態を反映する
        /// </summary>
        void GameObject::Activation()
        {
            if (m_isActive || IsPendingDestroy())
            {
                return;
            }

            m_isActive = true;
            OnEnable();
            RefreshComponentsActiveState();
        }

        /// <summary>
        /// 自身を無効にし、所有するコンポーネントへ状態を反映する
        /// </summary>
        void GameObject::Deactivation()
        {
            if (!m_isActive)
            {
                return;
            }

            m_isActive = false;
            OnDisable();
            RefreshComponentsActiveState();
        }

        /// <summary>
        /// 全てのコンポーネントのUpdateを呼び出す
        /// </summary>
        void GameObject::Update()
        {
            // 追加による再確保に影響されず、今回の走査開始時点のComponentだけを処理する。
            const auto count = m_components.size();
            for (size_t index = 0; index < count; ++index)
            {
                auto comp = m_components[index];

                if (comp && IsExistence() && comp->IsExistence() && comp->IsActiveInHierarchy())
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
            // 追加による再確保に影響されず、今回の走査開始時点のComponentだけを処理する。
            const auto count = m_components.size();
            for (size_t index = 0; index < count; ++index)
            {
                auto comp = m_components[index];

                if (comp && IsExistence() && comp->IsExistence() && comp->IsActiveInHierarchy())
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
            // 追加による再確保に影響されず、今回の走査開始時点のComponentだけを処理する。
            const auto count = m_components.size();
            for (size_t index = 0; index < count; ++index)
            {
                auto comp = m_components[index];

                if (comp && IsExistence() && comp->IsExistence() && comp->IsActiveInHierarchy())
                {
                    comp->FixedUpdate();
                }
            }
        }

        /// <summary>
        /// 指定されたIDのコンポーネントの参照を取り除く
        /// </summary>
        /// <param name="component">取り除くコンポーネントのポインタ</param>
        void GameObject::DetachComponent(my::observer_ptr<Component::Component> component)
        {
            std::erase(m_components, component);

            if (m_pTransform.get() == component)
            {
                m_pTransform.reset();
            }
        }

        /// <summary>
        /// 所有する全コンポーネントの実行可能状態を再計算する内部関数
        /// </summary>
        void GameObject::RefreshComponentsActiveState()
        {
            // 通知中の追加・削除に影響されないよう、開始時点のIDを保存する。
            std::vector<Component::Component::ID> componentIDs;

            componentIDs.reserve(m_components.size());

            for (auto component : m_components)
            {
                componentIDs.emplace_back(component->GetId());
            }

            for (const auto id : componentIDs)
            {
                if (auto comp = Component::Component::FindByID<Component::Component>(id))
                {
                    comp->RefreshActiveInHierarchy();
                }
            }
        }
    }  // namespace Object
}  // namespace Game
