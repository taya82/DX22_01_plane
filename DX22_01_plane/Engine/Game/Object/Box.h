#pragma once

#include <my/observer_ptr.h>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "GameObject.h"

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
            Box(Core::Layer layer,
                my::observer_ptr<Scene::GameScene> scene,
                const Common::Math::Vector3& position = Common::Math::Vector3::Zero,
                const Common::Math::Vector3& size     = Common::Math::Vector3::One,
                const Common::Math::Vector3& rotation = Common::Math::Vector3::Zero);

            void Update() override;

            // 位置の設定
            void SetPosition(const Common::Math::Vector3& position);
            void SetPosition(float x, float y, float z);

            // サイズの設定
            void SetSize(const Common::Math::Vector3& size);
            void SetSize(float x, float y, float z);

            // 回転の設定（度数法）
            void SetRotation(const Common::Math::Vector3& rotation);
            void SetRotation(float x, float y, float z);

        protected:
            void OnAwake() override;
            void OnDestroy() override;

        private:
            Common::Math::Vector3 m_position;
            Common::Math::Vector3 m_size;
            Common::Math::Vector3 m_rotation;
            my::observer_ptr<Component::BoxCollider> m_pBoxCollider;
            my::observer_ptr<Component::MeshRenderer> m_pMeshRenderer;
            my::observer_ptr<Component::Rigidbody> m_pRigidbody;
        };
    }  // namespace Object
}  // namespace Game
