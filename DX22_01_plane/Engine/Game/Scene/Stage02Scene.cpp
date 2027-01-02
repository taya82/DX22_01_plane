//インクルード=================================================
#include "Stage02Scene.h"

#include <array>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/System/Scene/SceneFactory.h"
#include "SceneTypes.h"

REGISTER_SCENE(Game::Scene::Stage02Scene);

namespace Game
{
    namespace Scene
    {
        namespace
        {
            constexpr char STAGE_LABEL[] = "STAGE 02";
            constexpr Common::Math::Vector3 START_POSITION {-1830.0f, 29.13f, 1530.0f};
            constexpr float START_YAW = 180.0f;
            constexpr auto START_SHOT = Object::TimeAttackCamera::StartShot::WheelSide;

            // 西側の谷を南へ下り、起伏の間を縫って連続したうねりを抜ける。
            const std::array<Object::CheckPoint::Placement, 19> CHECK_POINTS {{
                {{-1822.05f, 22.71f, 1435.0f}, 178.87f, 12.0f},  {{-1831.22f, 20.08f, 1378.0f}, -161.73f, 12.0f},
                {{-1869.07f, 17.56f, 1266.0f}, -173.41f, 12.0f}, {{-1858.75f, 17.66f, 1179.0f}, 164.49f, 12.0f},
                {{-1844.36f, 18.29f, 1129.0f}, 165.26f, 12.0f},  {{-1859.53f, 17.76f, 985.0f}, -152.06f, 12.0f},
                {{-1903.51f, 16.66f, 889.0f}, -168.4f, 12.0f},   {{-1901.72f, 18.07f, 828.0f}, 167.49f, 12.0f},
                {{-1870.03f, 23.6f, 688.0f}, -179.74f, 12.0f},   {{-1871.38f, 27.0f, 600.0f}, -178.96f, 12.0f},
                {{-1867.96f, 35.39f, 505.0f}, 168.12f, 12.0f},   {{-1855.02f, 42.48f, 430.0f}, -179.1f, 12.0f},
                {{-1881.04f, 46.02f, 342.0f}, -155.42f, 12.0f},  {{-1905.29f, 46.69f, 213.0f}, 171.9f, 12.0f},
                {{-1884.01f, 48.08f, 120.0f}, 167.0f, 12.0f},    {{-1877.03f, 49.29f, 30.0f}, -168.68f, 12.0f},
                {{-1917.37f, 46.49f, -58.0f}, -153.2f, 12.0f},   {{-1912.5f, 45.03f, -190.0f}, 153.21f, 12.0f},
                {{-1889.34f, 44.33f, -270.0f}, 172.52f, 12.0f},
            }};

            const Object::CheckPoint::Placement GOAL {{-1868.0f, 41.18f, -350.0f}, 180.0f, 14.0f};
        }  // namespace

        /// <summary>
        /// ステージの配置とスタート演出を設定する
        /// </summary>
        Stage02Scene::Stage02Scene() :
            TimeAttackScene(STAGE02_SCENE, {STAGE_LABEL, START_POSITION, START_YAW, CHECK_POINTS, GOAL, START_SHOT})
        {}
    }  // namespace Scene
}  // namespace Game
