#pragma once

#include "Component.h"
#include "Engine/Common/TypeInfoMacro.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 車両の再配置とモデル変更の通知を受け取るコンポーネントの基底クラス
        /// </summary>
        class CarComponent : public Component
        {
            TYPE_INFO(CarComponent, &Component::s_typeInfo);

        public:
            using Component::Component;

            /// <summary>
            /// 車体と足回りの再配置後に、移動前の状態をリセットする。
            /// </summary>
            virtual void OnVehicleReset() {}

            /// <summary>
            /// 車体モデルの設定後に、モデルに依存する情報を取得し直す。
            /// </summary>
            virtual void OnVehicleModelChanged() {}
        };
    }  // namespace Component
}  // namespace Game
