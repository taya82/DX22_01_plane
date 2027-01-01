#pragma once

#include <my/observer_ptr.h>

#include "Component.h"
#include "Engine/Common/TypeInfoMacro.h"

namespace Game
{
    namespace Object
    {
        class Car;
        class TitleCar;
    }  // namespace Object

    namespace Component
    {
        /// <summary>
        /// 所有車両への参照を保持し、再配置とモデル変更の通知を受け取るコンポーネントの基底クラス
        /// </summary>
        class CarComponent : public Component
        {
            TYPE_INFO(CarComponent, &Component::s_typeInfo);

        public:
            explicit CarComponent(Game::Object::GameObject& owner);

            /// <summary>
            /// 車体と足回りの再配置後に、移動前の状態をリセットする。
            /// </summary>
            virtual void OnVehicleReset() {}

            /// <summary>
            /// 車体モデルの設定後に、モデルに依存する情報を取得し直す。
            /// </summary>
            virtual void OnVehicleModelChanged() {}

        protected:
            const my::observer_ptr<const Game::Object::Car> m_pCar;
            const my::observer_ptr<const Game::Object::TitleCar> m_pTitleCar;
        };
    }  // namespace Component
}  // namespace Game
