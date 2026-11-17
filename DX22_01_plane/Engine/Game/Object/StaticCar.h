#pragma once

#include "Car.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// タイトル画面などに配置する、操作入力を受け付けない車。
        /// サスペンションや車輪を含む物理挙動はCarから継承する。
        /// </summary>
        class StaticCar : public Car
        {
            TYPE_INFO(StaticCar, &Car::s_typeInfo);

        public:
            StaticCar(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene);

            void OnAwake() override;

            void Update() override;
        };
    }  // namespace Object
}  // namespace Game
