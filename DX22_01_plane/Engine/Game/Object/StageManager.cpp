//インクルード=================================================
#include "StageManager.h"

#include <utility>

#include "Engine/Game/Component/Transform.h"
#include "Engine/Utility/Timer.h"
#include "Goal.h"

namespace Game
{
    namespace Object
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="layer">レイヤー</param>
        /// <param name="scene">シーン</param>
        /// <param name="car">車</param>
        /// <param name="checkPoints">チェックポイントのリスト</param>
        /// <param name="goal">ゴール</param>
        StageManager::StageManager(Core::Layer layer,
                                   my::observer_ptr<Scene::GameScene> scene,
                                   my::observer_ptr<Component::Transform> car,
                                   std::vector<my::observer_ptr<CheckPoint>> checkPoints,
                                   my::observer_ptr<Goal> goal) :
            GameObject(layer, scene),
            m_car(car),
            m_checkPoints(std::move(checkPoints)),
            m_goal(goal)
        {}

        /// <summary>
        /// 初期化処理
        /// </summary>
        void StageManager::OnAwake()
        {
            GameObject::OnAwake();
            GetNextGate().SetHighlighted(true);
        }

        /// <summary>
        /// PhysXが反映した直前の移動を調べ、ゴールでは交点までの時間だけを加算する
        /// </summary>
        void StageManager::FixedUpdate()
        {
            GameObject::FixedUpdate();
            if (m_state != State::Running)
            {
                return;
            }

            // 車の原点は車体下部にあるため、通過の基準を車体中央寄りに置く。
            const auto position = m_car->GetPosition() + DirectX::SimpleMath::Vector3::UnitY;
            const auto previous = std::exchange(m_previousPosition, position);
            if (!previous)
            {
                return;  // 最初のFixedUpdateは、最初のPhysics::Stepの直前
            }

            constexpr double dt = Utility::Timer::FIXED_DELTA_TIME;
            auto& gate          = GetNextGate();
            if (const auto crossing = gate.FindCrossing(*previous, position))
            {
                if (m_nextIndex == m_checkPoints.size())
                {
                    m_time += dt * *crossing;
                    m_state = State::Finished;
                    return;
                }

                gate.SetHighlighted(false);
                ++m_nextIndex;
                GetNextGate().SetHighlighted(true);
            }
            m_time += dt;
        }

        /// <summary>
        /// カウントダウン終了後、次の物理ステップから計測を開始する
        /// </summary>
        void StageManager::StartRace()
        {
            if (m_state == State::Ready)
            {
                m_state = State::Running;
            }
        }

        /// <summary>
        /// 通過済みの個数を添字に使い、最後のチェックポイントを過ぎたらゴールを返す内部関数
        /// </summary>
        /// <returns>次のチェックポイントまたはゴール</returns>
        CheckPoint& StageManager::GetNextGate() const
        {
            if (m_nextIndex == m_checkPoints.size())
            {
                return *m_goal;
            }
            return *m_checkPoints[m_nextIndex];
        }
    }  // namespace Object
}  // namespace Game
