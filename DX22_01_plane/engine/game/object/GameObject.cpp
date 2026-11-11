//インクルード=================================================
#include "GameObject.h"

#include <algorithm>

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
            System::Object::Behaviour(scene),
            m_layer(layer),
            m_pGameScene(scene),
            m_isInScene(false)
        {}

        /// <summary>
        /// デフォルトデストラクタ
        /// </summary>
        GameObject::~GameObject() = default;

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
                const auto id = component->GetId();
                DestroyNow(component);
                DestroyComponent(id);
            }
        }

        /// <summary>
        /// 自身を有効にし、所有するコンポーネントへ状態を反映する
        /// </summary>
        void GameObject::Activation()
        {
            if (m_isActive)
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
        /// 初期化前のコンポーネントを登録する
        /// </summary>
        /// <param name="component">登録するコンポーネント</param>
        void GameObject::RegisterComponent(Component::Component& component)
        {
            m_components.emplace_back(&component);
        }

        /// <summary>
        /// 指定されたIDのコンポーネントを削除する
        /// </summary>
        /// <param name="id">削除するコンポーネントのID</param>
        void GameObject::DestroyComponent(Component::Component::ID id)
        {
            std::erase_if(m_components, [id](auto component) { return component->GetId() == id; });
            if (m_pTransform && m_pTransform->GetId() == id)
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
