#pragma once

#include <SimpleMath.h>
#include <my/observer_ptr.h>

#include "GameObject.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Component
    {
        class BoxCollider;
        class MeshRenderer;
        class Rigidbody;
    }  // namespace Component

    namespace Object
    {
        /// <summary>
        /// ボックスメッシュを使用するゲームオブジェクト
        /// </summary>
        class Box : public GameObject
        {
            TYPE_INFO(Box, &GameObject::s_typeInfo);

        public:
            explicit Box(Core::Layer layer,
                         my::observer_ptr<Scene::GameScene> scene,
                         const DirectX::SimpleMath::Vector3& position = DirectX::SimpleMath::Vector3::Zero,
                         const DirectX::SimpleMath::Vector3& size     = DirectX::SimpleMath::Vector3::One,
                         const DirectX::SimpleMath::Vector3& rotation = DirectX::SimpleMath::Vector3::Zero);
            ~Box() override;

            void Update() override;

            // 位置の設定
            void SetPosition(const DirectX::SimpleMath::Vector3& position);
            void SetPosition(float x, float y, float z);

            // サイズの設定
            void SetSize(const DirectX::SimpleMath::Vector3& size);
            void SetSize(float x, float y, float z);

            // 回転の設定（度数法）
            void SetRotation(const DirectX::SimpleMath::Vector3& rotation);
            void SetRotation(float x, float y, float z);

        protected:
            void OnAwake() override;
            void OnDestroy() override;

        private:
            DirectX::SimpleMath::Vector3 m_position;
            DirectX::SimpleMath::Vector3 m_size;
            DirectX::SimpleMath::Vector3 m_rotation;
            my::observer_ptr<Component::BoxCollider> m_pBoxCollider;
            my::observer_ptr<Component::MeshRenderer> m_pMeshRenderer;
            my::observer_ptr<Component::Rigidbody> m_pRigidbody;
        };
    }  // namespace Object
}  // namespace Game
