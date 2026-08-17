#pragma once

#include <SimpleMath.h>
#include <algorithm>
#include <array>
#include <cstddef>
#include <my/observer_ptr.h>

#include "Component.h"
#include "engine/common/TypeInfoMacro.h"

namespace Game
{
    namespace Component
    {
        class Rigidbody;
        class Transform;

        /// <summary>
        /// サスペンションホイールの設定
        /// </summary>
        struct SuspensionWheelSettings
        {
            DirectX::SimpleMath::Vector3 localAnchor =
                DirectX::SimpleMath::Vector3::Zero;  // サスペンションの取り付け位置（ローカル座標）
            float restLength        = 0.8f;          // サスペンションの自然長
            float wheelRadius       = 0.9f;          // タイヤの半径
            float springStiffness              = 1200.0f;  // スプリングの剛性（バネ定数）
            float compressionDamperCoefficient = 140.0f;   // 縮み側のダンパー係数
            float reboundDamperCoefficient     = 220.0f;   // 伸び側のダンパー係数
            float bumpStopStartRatio           = 0.75f;    // バンプストップが効き始める圧縮率
            float bumpStopMaxForce             = 3000.0f;  // 完全圧縮時の追加支持力
            float maxForce                     = 5000.0f;  // 1輪あたりの最大支持力
        };

        /// <summary>
        /// 前後アクスルのアンチロールバー設定
        /// </summary>
        struct AntiRollSettings
        {
            float frontStiffness = 500.0f;   // 前輪側のアンチロール剛性
            float rearStiffness  = 400.0f;   // 後輪側のアンチロール剛性
            float maxForce       = 1000.0f;  // 左右それぞれへ加える力の上限
        };

        /// <summary>
        /// サスペンションホイールの状態
        /// </summary>
        struct SuspensionWheelState
        {
            bool grounded       = false;  // 地面に接地しているかどうか
            float currentLength = 0.0f;   // 現在のサスペンションの長さ
            float compression   = 0.0f;   // サスペンションの圧縮量
            DirectX::SimpleMath::Vector3 hitPosition =
                DirectX::SimpleMath::Vector3::Zero;                                     // 接地している場合のヒット位置
            DirectX::SimpleMath::Vector3 hitNormal = DirectX::SimpleMath::Vector3::Up;  // 接地している場合のヒット法線
        };

        /// <summary>
        /// サスペンションコンポーネント
        /// </summary>
        class SuspensionComponent : public Component
        {
            TYPE_INFO(SuspensionComponent, &Component::s_typeInfo);

        public:
            static constexpr std::size_t WHEEL_COUNT = 4;
            using SettingsArray                      = std::array<SuspensionWheelSettings, WHEEL_COUNT>;
            using StateArray                         = std::array<SuspensionWheelState, WHEEL_COUNT>;

        private:
            SettingsArray m_settings;
            StateArray m_states;
            AntiRollSettings m_antiRollSettings;

            my::observer_ptr<Transform> m_pTransform;
            my::observer_ptr<Rigidbody> m_pRigidbody;

        private:
            // 同じアクスルの左右輪へ反対方向の力を加え、車体のロールを抑える
            void ApplyAntiRollForce(std::size_t leftWheelIndex,
                                    std::size_t rightWheelIndex,
                                    float stiffness,
                                    const DirectX::SimpleMath::Vector3& up);

        public:
            explicit SuspensionComponent(const SettingsArray& settings,
                                         const AntiRollSettings& antiRollSettings = {});

            void Initialize() override;
            void FixedUpdate() override;

        public:
            // --- ゲッター ---

            [[nodiscard]] const SuspensionWheelState& state(std::size_t wheelIndex) const
            {
                return m_states.at(wheelIndex);
            }

            [[nodiscard]] const StateArray& states() const
            {
                return m_states;
            }

            [[nodiscard]] std::size_t groundedWheelCount() const
            {
                return static_cast<std::size_t>(std::count_if(m_states.begin(),
                                                              m_states.end(),
                                                              [](const SuspensionWheelState& state)
                                                              {
                                                                  return state.grounded;
                                                              }));
            }
        };
    }  // namespace Component
}  // namespace Game
