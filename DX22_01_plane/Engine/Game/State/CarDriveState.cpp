//インクルード=================================================
#include "engine/game/state/CarDriveState.h"

#include <cmath>

namespace Game
{
    namespace State
    {
        namespace
        {
            constexpr float DIRECTION_SWITCH_SPEED  = 2.0f;

            /// <summary>
            /// 入力と前方向の速度から車の状態を決定する
            /// </summary>
            /// <param name="input">入力状態</param>
            /// <param name="forwardSpeed">前方向の速度</param>
            /// <returns>決定された車の状態</returns>
            CarDriveState::State ResolveState(CarDriveState::Input input, float forwardSpeed)
            {
                switch (input)
                {
                    case CarDriveState::Input::Forward:
                        return forwardSpeed < -DIRECTION_SWITCH_SPEED ? CarDriveState::State::Braking
                                                                      : CarDriveState::State::Forward;
                    case CarDriveState::Input::Reverse:
                        return forwardSpeed > DIRECTION_SWITCH_SPEED ? CarDriveState::State::Braking
                                                                     : CarDriveState::State::Reverse;
                    case CarDriveState::Input::None:
                        return CarDriveState::State::Coasting;
                }
                return CarDriveState::State::Coasting;
            }
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        CarDriveState::CarDriveState() :
            m_state(State::Coasting)
        {}

        /// <summary>
        /// 更新処理
        /// </summary>
        /// <param name="input">入力状態</param>
        /// <param name="forwardSpeed">前方向の速度</param>
        void CarDriveState::Update(Input input, float forwardSpeed)
        {
            if (!std::isfinite(forwardSpeed))
            {
                Reset();
                return;
            }

            m_state = ResolveState(input, forwardSpeed);
        }

        /// <summary>
        /// リセット処理
        /// </summary>
        void CarDriveState::Reset()
        {
            m_state = State::Coasting;
        }
    }  // namespace State
}  // namespace Game
