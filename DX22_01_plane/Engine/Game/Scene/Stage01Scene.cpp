//インクルード=================================================
#include "Stage01Scene.h"

#include <array>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/System/Scene/SceneFactory.h"
#include "SceneTypes.h"

REGISTER_SCENE(Game::Scene::Stage01Scene);

namespace Game
{
    namespace Scene
    {
        namespace
        {
            constexpr char STAGE_LABEL[] = "STAGE 01";
            constexpr Common::Math::Vector3 START_POSITION {-645.0f, 373.83f, -245.0f};
            constexpr float START_YAW = 0.0f;
            constexpr auto START_SHOT = Object::TimeAttackCamera::StartShot::Overview;

            // 台地を北へ登り、右回りで折り返して南側のゴールへ向かう。
            const std::array<Object::CheckPoint::Placement, 20> CHECK_POINTS {{
                {{-641.47f, 373.81f, -145.0f}, 19.04f, 11.5f},  {{-588.73f, 374.06f, -49.0f}, 9.13f, 11.5f},
                {{-620.39f, 374.63f, 32.0f}, -34.8f, 11.5f},    {{-649.74f, 374.26f, 106.0f}, 5.03f, 11.5f},
                {{-599.75f, 373.29f, 200.0f}, 31.28f, 11.5f},   {{-583.14f, 373.1f, 254.0f}, -3.91f, 11.5f},
                {{-659.77f, 371.39f, 388.0f}, -11.48f, 11.5f},  {{-635.43f, 371.18f, 465.0f}, 33.11f, 11.5f},
                {{-600.0f, 372.07f, 545.0f}, 0.07f, 11.5f},     {{-580.78f, 374.12f, 619.75f}, 28.83f, 11.5f},
                {{-528.75f, 379.32f, 675.43f}, 57.3f, 11.5f},   {{-453.47f, 386.3f, 699.77f}, 86.87f, 11.5f},
                {{-375.99f, 389.98f, 683.79f}, 116.44f, 11.5f}, {{-316.48f, 389.9f, 631.65f}, 146.01f, 11.5f},
                {{-290.46f, 385.21f, 556.94f}, 175.58f, 11.5f}, {{-285.47f, 379.52f, 461.95f}, 167.49f, 11.5f},
                {{-266.08f, 375.84f, 371.95f}, 178.11f, 11.5f}, {{-296.22f, 373.67f, 271.95f}, -156.53f, 11.5f},
                {{-311.02f, 370.48f, 191.95f}, 173.51f, 11.5f}, {{-283.15f, 368.15f, 91.95f}, 166.29f, 11.5f},
            }};

            const Object::CheckPoint::Placement GOAL {{-278.0f, 369.6f, -28.05f}, 180.0f, 13.0f};
        }  // namespace

        /// <summary>
        /// ステージの配置とスタート演出を設定する
        /// </summary>
        Stage01Scene::Stage01Scene() :
            TimeAttackScene(STAGE01_SCENE, {STAGE_LABEL, START_POSITION, START_YAW, CHECK_POINTS, GOAL, START_SHOT})
        {}
    }  // namespace Scene
}  // namespace Game
