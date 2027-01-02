//インクルード=================================================
#include "StageManager.h"

#include <utility>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Game/Component/Transform.h"
#include "Engine/Utility/Timer.h"
#include "Goal.h"

// API
#include "Engine/API/AudioManagerAPI.h"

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
        /// カウントダウン中はすべてのゲートを隠す
        /// </summary>
        void StageManager::OnAwake()
        {
            GameObject::OnAwake();
            RefreshGates();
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

            const auto position = GetCrossingPosition();
            const auto previous = std::exchange(m_previousPosition, position);
            if (!previous)
            {
                return;  // 最初のFixedUpdateは、最初のPhysics::Stepの直前
            }

            constexpr double dt = Utility::Timer::FIXED_DELTA_TIME;
            auto& gate          = GetGate(m_nextIndex);
            if (const auto crossing = gate.FindCrossing(*previous, position))
            {
                if (m_nextIndex == m_checkPoints.size())
                {
                    m_time += dt * *crossing;
                    m_state = State::Finished;
                    API::Audio().Play("FinishSE");
                    return;
                }

                gate.MarkPassed((position - *previous) / Utility::Timer::FIXED_DELTA_TIME);
                API::Audio().Play("CheckpointSE");
                ++m_nextIndex;
                RefreshGates();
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
                RefreshGates();
            }
        }

        /// <summary>
        /// 瞬間移動した区間を通過判定に含めず、計測と通過順を維持する
        /// </summary>
        void StageManager::ResetCrossingOrigin()
        {
            m_previousPosition = GetCrossingPosition();
        }

        /// <summary>
        /// 車の原点は車体下部にあるため、通過の基準を車体中央寄りに置く
        /// </summary>
        /// <returns>通過判定に使う車体の位置</returns>
        Common::Math::Vector3 StageManager::GetCrossingPosition() const
        {
            return m_car->GetPosition() + Common::Math::Vector3::UnitY;
        }

        /// <summary>
        /// 走行HUDを直前に通ったゲートの光と同期させる
        /// </summary>
        /// <returns>通過演出の進行度。最初のゲートを通るまでは終了値の1</returns>
        float StageManager::GetLastPassEffectProgress() const
        {
            return m_nextIndex == 0 ? 1.0f : m_checkPoints[m_nextIndex - 1]->GetPassEffectProgress();
        }

        /// <summary>
        /// 通過順の添字からゲートを返し、最後のチェックポイントの次をゴールとして扱う内部関数
        /// </summary>
        /// <param name="index">通過順の添字（0からチェックポイントの個数まで）</param>
        /// <returns>チェックポイントまたはゴール</returns>
        CheckPoint& StageManager::GetGate(std::size_t index) const
        {
            if (index == m_checkPoints.size())
            {
                return *m_goal;
            }
            return *m_checkPoints[index];
        }

        /// <summary>
        /// 未通過のゲートのうち、レース開始後は次の2つを表示し、先頭を明るくする
        /// </summary>
        void StageManager::RefreshGates()
        {
            for (std::size_t index = m_nextIndex; index <= m_checkPoints.size(); ++index)
            {
                auto& gate = GetGate(index);
                gate.SetVisible(m_state != State::Ready && (index == m_nextIndex || index == m_nextIndex + 1));
                gate.SetHighlighted(index == m_nextIndex);
            }
        }
    }  // namespace Object
}  // namespace Game
