#pragma once

#include <SimpleMath.h>
#include <algorithm>
#include <array>
#include <cstddef>
#include <my/observer_ptr.h>
#include <string>

#include "Component.h"
#include "engine/common/TypeInfoMacro.h"
#include "engine/game/data/SuspensionTuningProfile.h"

namespace physx
{
    class PxD6Joint;
}
namespace Game::Object
{
    class Wheel;
}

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
            float restLength      = 0.9f;            // サスペンションの自然長（最大ストロークを収容する）
            float springStiffness = 1200.0f;         // スプリングの剛性（バネ定数）
            float strokeLength    = Data::SuspensionAxleTuning::DEFAULT_FRONT_STROKE_LENGTH;  // 最大圧縮ストローク
            float compressionDamperCoefficient = 140.0f;                                      // 縮み側のダンパー係数
            float reboundDamperCoefficient     = 220.0f;                                      // 伸び側のダンパー係数
            float bumpStopStartRatio           = 0.75f;    // バンプストップが効き始める圧縮率
            float bumpStopMaxForce             = 3000.0f;  // 完全圧縮時の追加支持力
            float maxForce                     = 5000.0f;  // ばね・ダンパー力の上限（ストローク端の拘束力は別）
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
            bool grounded          = false;  // 地面に接地しているかどうか
            float currentLength    = 0.0f;   // 現在のサスペンションの長さ
            float compression      = 0.0f;   // サスペンションの圧縮量
            float compressionRatio = 0.0f;   // ストロークに対する圧縮率（0～1）
            float springForce      = 0.0f;   // バンプストップを含むばね力
            float damperForce      = 0.0f;   // 縮み・伸び方向を含むダンパー力
            float suspensionForce  = 0.0f;   // ばね・ダンパー力の推定値（符号付き）
            float antiRollForce    = 0.0f;   // アンチロールバーが加えた符号付きの力
            float totalForce       = 0.0f;   // 推定支持力とアンチロール力の合計（ストローク端の拘束力は除く）
            DirectX::SimpleMath::Vector3 hitPosition =
                DirectX::SimpleMath::Vector3::Zero;                                     // 接地している場合のヒット位置
            DirectX::SimpleMath::Vector3 hitNormal = DirectX::SimpleMath::Vector3::Up;  // 接地している場合のヒット法線
        };

        /// <summary>
        /// 車体と車輪をジョイントで接続し、ばね・減衰・ストローク制限と
        /// 操舵、アンチロールを制御するコンポーネント
        /// </summary>
        class Suspension : public Component
        {
            TYPE_INFO(Suspension, &Component::s_typeInfo);

        public:
            static constexpr std::size_t WHEEL_COUNT = 4;
            using SettingsArray                      = std::array<SuspensionWheelSettings, WHEEL_COUNT>;
            using StateArray                         = std::array<SuspensionWheelState, WHEEL_COUNT>;
            using WheelArray                         = std::array<my::observer_ptr<Object::Wheel>, WHEEL_COUNT>;

        public:
            // 各配列の順序は「前右、後右、前左、後左」。車輪は初期化済みで、Suspensionより後に破棄する。
            Suspension(const WheelArray& wheels, const SettingsArray& settings, const AntiRollSettings& antiRollSettings = {});

            void Initialize() override;
            void Finalize() override;
            void FixedUpdate() override;
            void LateUpdate() override;

            void ResetWheelPoses();

            [[nodiscard]] bool IsReady() const;

            // 車輪の取付位置などを含む設定一式を反映する
            void ApplySettings(const SettingsArray& settings, const AntiRollSettings& antiRollSettings);

            // プレイヤーが調整可能な項目だけを前後輪へ反映する
            void ApplyTuningProfile(const Data::SuspensionTuningProfile& profile);

        public:
            // --- ゲッター ---

            [[nodiscard]] const SettingsArray& GetSettings() const
            {
                return m_settings;
            }

            [[nodiscard]] const AntiRollSettings& GetAntiRollSettings() const
            {
                return m_antiRollSettings;
            }

            [[nodiscard]] Data::SuspensionTuningProfile GetTuningProfile() const
            {
                return BuildTuningProfile();
            }

            [[nodiscard]] const SuspensionWheelState& GetState(std::size_t wheelIndex) const
            {
                return m_states.at(wheelIndex);
            }

            [[nodiscard]] const StateArray& GetStates() const
            {
                return m_states;
            }

            [[nodiscard]] std::size_t GetGroundedWheelCount() const
            {
                return static_cast<std::size_t>(std::count_if(m_states.begin(),
                                                              m_states.end(),
                                                              [](const SuspensionWheelState& state)
                                                              {
                                                                  return state.grounded;
                                                              }));
            }

            // --- セッター ---

            void SetSteeringAngle(float radians)
            {
                if (!std::isfinite(radians) || radians == m_steeringAngle)
                {
                    return;
                }

                m_steeringAngle = radians;
                ApplySteeringAngle();
            }

        private:
            SettingsArray m_settings;
            StateArray m_states;
            AntiRollSettings m_antiRollSettings;
            WheelArray m_wheels;
            std::array<physx::PxD6Joint*, WHEEL_COUNT> m_joints = {};
            float m_steeringAngle                               = 0.0f;

            my::observer_ptr<Transform> m_pTransform;
            my::observer_ptr<Rigidbody> m_pRigidbody;

#ifdef _DEBUG
            static constexpr std::size_t TELEMETRY_HISTORY_SIZE = 300;
            using TelemetryHistory                              = std::array<float, TELEMETRY_HISTORY_SIZE>;

            std::array<TelemetryHistory, WHEEL_COUNT> m_compressionHistory = {};
            std::array<TelemetryHistory, WHEEL_COUNT> m_forceHistory       = {};
            std::size_t m_telemetryWriteIndex                              = 0;
            std::size_t m_telemetrySampleCount                             = 0;
            std::string m_debugFunctionName;
#endif

        private:
            void OnEnable() override;
            void OnDisable() override;

            void ConfigureJoints();
            void UpdateStates();

            // 同じアクスルの左右輪へ反対方向の力を加え、車体のロールを抑える
            void ApplyAntiRollForce(std::size_t leftWheelIndex,
                                    std::size_t rightWheelIndex,
                                    float stiffness,
                                    const DirectX::SimpleMath::Vector3& up);
            // 現在の操舵角を操舵対象のジョイントに反映する
            void ApplySteeringAngle();

            // サスペンションのチューニング設定を生成する内部関数
            [[nodiscard]] Data::SuspensionTuningProfile BuildTuningProfile() const;

#ifdef _DEBUG
            void RecordTelemetry();
            void DrawDebugUI();
            void ClearTelemetry();
#endif
        };
    }  // namespace Component
}  // namespace Game
