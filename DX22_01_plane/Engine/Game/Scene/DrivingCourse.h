#pragma once

#include <SimpleMath.h>
#include <my/observer_ptr.h>
#include <string>

namespace Game
{
    namespace Object
    {
        class Car;
        class SpeedMeter;
    }  // namespace Object

    namespace Scene
    {
        class GameScene;

        /// <summary>
        /// フリーランとタイムアタックで使用する砂漠、車、走行UIを準備する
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
            };

            [[nodiscard]] bool LoadAssets(const std::string& sceneName);
            [[nodiscard]] Objects Create(GameScene& scene, const DirectX::SimpleMath::Vector3& startPosition, float startYaw = 0.0f);
        }  // namespace DrivingCourse
    }  // namespace Scene
}  // namespace Game
