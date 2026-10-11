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
            Core::Behaviour(scene),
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
        void GameObject::Initialize()
        {
            // トランスフォーム
            m_pTransform = AddComponent<Component::Transform>();
        }

        /// <summary>
        /// 子の破棄前に、シーンでの実行を終了する
        /// </summary>
        void GameObject::Finalize()
        {
            m_isInScene = false;
        }

        /// <summary>
        /// 所有する全コンポーネントの実行可能状態を再計算する
        /// </summary>
        void GameObject::OnEnable()
        {
            // 追加による再確保に影響されず、今回の走査開始時点のComponentだけを処理する。
            const auto count = m_componentIDs.size();
            for (size_t index = 0; index < count; ++index)
            {
                const auto id = m_componentIDs[index];
                if (auto comp = Component::Component::FindByID<Component::Component>(id))
                {
                    comp->RefreshActiveInHierarchy();
                }
            }
        }

        /// <summary>
        /// 所有する全コンポーネントの実行可能状態を再計算する
        /// </summary>
        void GameObject::OnDisable()
        {
            // 追加による再確保に影響されず、今回の走査開始時点のComponentだけを処理する。
            const auto count = m_componentIDs.size();
            for (size_t index = 0; index < count; ++index)
            {
                const auto id = m_componentIDs[index];
                if (auto comp = Component::Component::FindByID<Component::Component>(id))
                {
                    comp->RefreshActiveInHierarchy();
                }
            }
        }

        /// <summary>
        /// 自身の終了処理後、アタッチされたComponentを破棄する
        /// </summary>
        void GameObject::OnDestroy()
        {
            Core::Behaviour::OnDestroy();

            // 追加順の逆に破棄し、最初に追加されたTransformを最後まで残す。
            while (!m_componentIDs.empty())
            {
                const auto id = m_componentIDs.back();
                DestroyNow(Component::Component::FindByID(id));
                std::erase(m_componentIDs, id);
            }
        }

        /// <summary>
        /// 全てのコンポーネントのUpdateを呼び出す
        /// </summary>
        void GameObject::Update()
        {
            // 追加による再確保に影響されず、今回の走査開始時点のComponentだけを処理する。
            const auto count = m_componentIDs.size();
            for (size_t index = 0; index < count; ++index)
            {
                const auto id = m_componentIDs[index];
                auto comp     = Component::Component::FindByID<Component::Component>(id);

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
            const auto count = m_componentIDs.size();
            for (size_t index = 0; index < count; ++index)
            {
                const auto id = m_componentIDs[index];
                auto comp     = Component::Component::FindByID<Component::Component>(id);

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
            const auto count = m_componentIDs.size();
            for (size_t index = 0; index < count; ++index)
            {
                const auto id = m_componentIDs[index];
                auto comp     = Component::Component::FindByID<Component::Component>(id);

                if (comp && IsExistence() && comp->IsExistence() && comp->IsActiveInHierarchy())
                {
                    comp->FixedUpdate();
                }
            }
        }

        /// <summary>
        /// 指定されたIDのコンポーネントを削除する
        /// </summary>
        /// <param name="id">削除するコンポーネントのID</param>
        void GameObject::DestroyComponent(Component::Component::ID id)
        {
            std::erase(m_componentIDs, id);
            if (m_pTransform && m_pTransform->GetId() == id)
            {
                m_pTransform.reset();
            }
        }
    }  // namespace Object
}  // namespace Game
