//インクルード=================================================
#include "Stage03Scene.h"

#include <array>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/System/Scene/SceneFactory.h"
#include "SceneTypes.h"

REGISTER_SCENE(Game::Scene::Stage03Scene);

namespace Game
{
    namespace Scene
    {
        namespace
        {
            constexpr char STAGE_LABEL[] = "STAGE 03";
            constexpr Common::Math::Vector3 START_POSITION {1690.0f, 30.69f, -1675.0f};
            constexpr float START_YAW = -90.0f;
            constexpr auto START_SHOT = Object::TimeAttackCamera::StartShot::DuneFlyback;

            // 南側の砂丘を西へ越え、踏み切りの手前と着地先のゲートを順に通る。
            const std::array<Object::CheckPoint::Placement, 19> CHECK_POINTS {{
                {{1600.0f, 27.72f, -1674.35f}, -89.43f, 13.0f},  {{1547.0f, 27.73f, -1674.01f}, -89.91f, 13.0f},
                {{1445.0f, 26.19f, -1707.06f}, -114.21f, 13.0f}, {{1347.0f, 27.4f, -1718.85f}, -84.73f, 13.0f},
                {{1245.0f, 29.8f, -1710.88f}, -87.36f, 13.0f},   {{1164.0f, 29.12f, -1683.5f}, -63.49f, 13.0f},
                {{1107.0f, 30.31f, -1660.29f}, -76.57f, 13.0f},  {{986.0f, 30.73f, -1706.35f}, -118.99f, 13.0f},
                {{879.0f, 31.1f, -1706.58f}, -76.44f, 13.0f},    {{772.0f, 35.76f, -1688.11f}, -68.11f, 13.0f},
                {{685.0f, 43.73f, -1663.38f}, -102.96f, 13.0f},  {{607.0f, 46.99f, -1685.0f}, -90.04f, 13.0f},
                {{537.0f, 48.36f, -1716.56f}, -129.46f, 13.0f},  {{414.0f, 48.28f, -1815.0f}, -108.28f, 13.0f},
                {{337.0f, 45.21f, -1837.15f}, -123.11f, 13.0f},  {{260.0f, 36.65f, -1904.24f}, -132.34f, 13.0f},
                {{202.0f, 36.31f, -1945.18f}, -112.73f, 13.0f},  {{67.0f, 42.93f, -1930.23f}, -77.85f, 13.0f},
                {{-26.0f, 39.09f, -1934.27f}, -104.61f, 13.0f},
            }};

            const Object::CheckPoint::Placement GOAL {{-120.0f, 34.45f, -1953.0f}, -90.0f, 14.0f};
        }  // namespace

        /// <summary>
        /// ステージの配置とスタート演出を設定する
        /// </summary>
        Stage03Scene::Stage03Scene() :
            TimeAttackScene(STAGE03_SCENE, {STAGE_LABEL, START_POSITION, START_YAW, CHECK_POINTS, GOAL, START_SHOT})
        {}
    }  // namespace Scene
}  // namespace Game
