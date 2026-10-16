#pragma once

#include <SimpleMath.h>
#include <my/observer_ptr.h>

#include "GameObject.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Component
    {
        class MeshRenderer;
    }

    namespace Object
    {
        //-----------------------------------------------------------------------------
        // Poleクラス
        //-----------------------------------------------------------------------------
        class Pole : public GameObject
        {
            TYPE_INFO(Pole, &GameObject::s_typeInfo);

        public:
            explicit Pole(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);
            ~Pole();


            void Update();

            // 位置の設定
            void SetPosition(float x, float y, float z);
            void SetPosition(DirectX::SimpleMath::Vector3 pos);
            void SetCollisionState(bool sts)
            {
                m_collisionFg = sts;
            }
            bool GetCollisionState()
            {
                return m_collisionFg;
            }

        protected:
            void OnAwake() override;
            void OnDestroy() override;

        private:
            // 描画の機能
            my::observer_ptr<Component::MeshRenderer> m_pMeshRenderer;

            bool m_collisionFg;
        };
    }  // namespace Object
}  // namespace Game