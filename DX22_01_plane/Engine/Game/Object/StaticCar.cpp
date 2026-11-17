//インクルード=================================================
#include "StaticCar.h"

#include "engine/game/component/Rigidbody.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// Carと同じ構成で配置用の車を生成する。
        /// </summary>
        /// <param name="layer">レイヤー</param>
        /// <param name="scene">所属しているシーン</param>
        StaticCar::StaticCar(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            Car(layer, scene)
        {}

        /// <summary>
        /// Z軸方向の移動を凍結
        /// </summary>
        void StaticCar::OnAwake()
        {
            Car::OnAwake();

            auto rigidbody = FindComponent<Component::Rigidbody>();
            rigidbody->AddConstraints(Component::RigidbodyConstraints::FreezePositionZ);
        }

        /// <summary>
        /// 操作入力を読み取らず、所有コンポーネントだけを更新する。
        /// </summary>
        void StaticCar::Update()
        {
            GameObject::Update();
        }
    }  // namespace Object
}  // namespace Game
