#pragma once

#include <my/observer_ptr.h>
#include <string>

#include "Engine/Common/Math/MathTypes.h"

namespace Game
{
    namespace Component
    {
        class CarRecovery;
    }

    namespace Object
    {
        class Car;
        class Ground;
        class SpeedMeter;
    }  // namespace Object

    namespace Scene
    {
        class GameScene;

        /// <summary>
        /// タイトルと走行シーンで使用する砂漠、車、走行UIを準備する
        /// </summary>
        namespace DrivingCourse
        {
            inline constexpr float COUNTDOWN_SECONDS = 3.0f;  // 走行開始までの時間 [s]

            /// <summary>
            /// 砂漠の走行に共通するオブジェクト
            /// </summary>
            struct Objects
            {
                my::observer_ptr<Object::Car> car;
                my::observer_ptr<Object::SpeedMeter> speedMeter;
                my::observer_ptr<Component::CarRecovery> recovery;
            };

            [[nodiscard]] bool LoadGroundAssets(const std::string& sceneName);
            [[nodiscard]] my::observer_ptr<Object::Ground> CreateGround(GameScene& scene);

            [[nodiscard]] bool LoadAssets(const std::string& sceneName);
            [[nodiscard]] Objects Create(GameScene& scene, const Common::Math::Vector3& startPosition, float startYaw = 0.0f);
        }  // namespace DrivingCourse
    }  // namespace Scene
}  // namespace Game
