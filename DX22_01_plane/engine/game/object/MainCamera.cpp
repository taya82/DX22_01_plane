//インクルード=================================================
#include "MainCamera.h"

#include <algorithm>
#include <cfloat>
#include <cmath>

#include "Engine/Game/Component/PerspectiveCamera.h"
#include "Engine/Game/Component/Rigidbody.h"
#include "Engine/Game/Component/Transform.h"
#include "Engine/Game/Component/Wheel.h"
#include "Engine/Game/Data/CameraSettingsIO.h"
#include "Engine/Game/Math/CameraShake.h"
#include "Engine/Game/Object/Car.h"

#ifdef _DEBUG
    #include <external/ImGui/imgui.h>

    #include "Engine/System/UI/Renderer.h"
#endif

// API
#include "Engine/API/InputManagerAPI.h"
#include "Engine/API/TimerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Object
    {
        namespace
        {
            constexpr float HIGH_SPEED_FOV_DEG   = 70.0f;   // 高速走行時の垂直視野角 [度]
            constexpr float FULL_FOV_SPEED_KMH   = 100.0f;  // 視野角が最大になる水平速度 [km/h]
            constexpr float VERTICAL_SPEED_RESPONSE = 60.0f;  // 車体の上下速度に含まれる短い振動を抑える応答 [1/s]
            constexpr float SLOPE_RESPONSE       = 4.0f;    // 車体の前後の傾きに追従する速さ [1/s]
            constexpr float MAX_SLOPE_DEG        = 60.0f;   // 急な姿勢変化で視点が回りすぎないための上限 [度]
            constexpr float STOP_RADIUS          = 0.015f;  // 停車中に許容する水平位置の揺れ [m]
            constexpr float STOP_CONFIRM_TIME    = 0.15f;   // 停車を確定するまでの時間 [s]
            constexpr float TELEPORT_DISTANCE    = 20.0f;   // リスポーンとみなす1フレームの移動距離
            constexpr float RESET_FRAME_TIME     = 0.25f;   // 追従履歴を初期化する長いフレームの秒数
            constexpr float STICK_DEAD_ZONE      = 0.24f;   // 右スティックの入力を無視するデッドゾーンの大きさ（0～1）
            constexpr float STICK_RELEASE_ZONE   = 0.18f;   // 境界付近の揺れで操作開始・終了を繰り返さない
            constexpr float MANUAL_VIEW_RESPONSE = 5.0f;    // 右スティックの入力に対する回り込み角度と仰角の応答係数（大きいほど素早く追従する）
            constexpr float MANUAL_MAX_ROTATION_SPEED_DEG = 180.0f;                 // 手動視点の最大角速度（度/秒）。下入力の即時切替は除く
            constexpr float MANUAL_ELEVATION              = DirectX::XM_PI / 9.0f;  // 上入力で最大20度高くする
            constexpr float UPHILL_ELEVATION_RATIO        = 0.5f;                   // 上り坂の傾きに対して、視点を追加で持ち上げる角度の割合
            constexpr float UPHILL_MAX_ELEVATION          = DirectX::XM_PI / 12.0f;  // 上り坂で追加する仰角の上限（15度）

            /// <summary>
            /// 指数関数による補間率を計算する
            /// </summary>
            /// <param name="response">追従の応答係数（0以上。大きいほど素早く追従する）</param>
            /// <param name="dt">前フレームからの経過時間（秒、0以上）</param>
            /// <returns>経過時間に応じた0～1の補間率</returns>
            float FollowAlpha(float response, float dt)
            {
                // dtが増えても補間率が1を超えない指数補間。
                return 1.0f - std::exp(-response * dt);
            }

            /// <summary>
            /// 臨界減衰によって、値とその変化速度を滑らかに更新する
            /// </summary>
            /// <param name="target">追従先の目標値</param>
            /// <param name="response">追従の応答係数（正の値。大きいほど素早く追従する）</param>
            /// <param name="dt">前フレームからの経過時間（秒、0以上）</param>
            /// <param name="value">現在の値。更新後の値が格納される</param>
            /// <param name="velocity">現在の変化速度（値／秒）。更新後の速度が格納され、次回の計算に引き継ぐ</param>
            void SmoothFollow(float target, float response, float dt, float& value, float& velocity)
            {
                const float offset = value - target;
                const float step   = (velocity + response * offset) * dt;
                const float decay  = std::exp(-response * dt);
                value              = target + (offset + step) * decay;
                velocity           = (velocity - response * step) * decay;
            }

        }  // namespace

        /// <summary>
        /// レイヤーを設定とメンバ変数の初期化
        /// </summary>
        /// <param name="layer">設定先のレイヤー</param>
        /// <param name="scene">所属しているシーン</param>
        MainCamera::MainCamera(Core::Layer layer, my::observer_ptr<Scene::GameScene> scene) :
            GameObject(layer, scene),
            m_settings(),
            m_settingsMessage(),
            m_camera(),
            m_targetTransform(),
            m_targetRigidbody(),
            m_targetCar(),
            m_followInitialized(false),
            m_previousTargetPosition(),
            m_forwardSpeed(0.0f),
            m_groundSpeedKmh(0.0f),
            m_groundSpeedRate(0.0f),
            m_followDirection(0.0f),
            m_directionVelocity(0.0f),
            m_cruiseForwardSpeed(0.0f),
            m_followDistance(m_settings.tpsDistance),
            m_distanceVelocity(0.0f),
            m_stationaryOrigin(),
            m_stationaryTime(0.0f),
            m_smoothedLookAt(),
            m_lookAhead(m_settings.lookAheadBase),
            m_lookAheadVelocity(0.0f),
            m_previousTargetDirection(0.0f),
            m_turnRate(0.0f),
            m_turnLookOffset(0.0f),
            m_turnLookVelocity(0.0f),
            m_followSlope(0.0f),
            m_followHeight(0.0f),
            m_verticalSpeed(0.0f),
            m_verticalSpringOffset(0.0f),
            m_verticalSpringVelocity(0.0f),
            m_launchShakeTime(0.0f),
            m_launchShakeStrength(0.0f),
            m_wasDrivingForward(false),
            m_manualYaw(0.0f),
            m_manualElevation(0.0f),
            m_manualBlend(0.0f),
            m_previousStickYaw(0.0f),
            m_manualTargetYaw(0.0f),
            m_stickActive(false)
#ifdef _DEBUG
            ,
            m_uiPanelName(),
            m_settingsDirty(false),
            m_settingsBaseline(),
            m_settingsGroup(0),
            m_settingsFineAdjust(false),
            m_settingsOnlyChanged(false),
            m_settingsUseSlider(false)
#endif
        {}

        /// <summary>
        /// カメラコンポーネントの追加とデバックの登録
        /// </summary>
        void MainCamera::OnAwake()
        {
            GameObject::OnAwake();
            Data::CameraSettingsIO::Load(m_settings, m_settingsMessage);
            m_followInitialized = false;

#ifdef _DEBUG
            m_settingsBaseline = m_settings;
            m_uiPanelName      = "メインカメラ調整";
            System::UI::RegisterPanel(m_uiPanelName,
                                      [this]()
                                      {
                                          DrawSettingsImGui();
                                      });
#endif

            m_camera = AddComponent<Component::PerspectiveCamera>();
            m_camera->RegisterTargetLayers({Core::Layer::DEFAULT, Core::Layer::BACKGROUND, Core::Layer::WORLD_OBJECT, Core::Layer::WORLD_EFFECT});

            m_pTransform->SetPosition(DSMath::Vector3(0.0f, 20.0f, 0.0f));
        }

        /// <summary>
        /// カメラの破棄処理
        /// </summary>
        void MainCamera::OnDestroy()
        {
#ifdef _DEBUG
            if (!m_uiPanelName.empty())
            {
                System::UI::UnregisterPanel(m_uiPanelName);
            }
            m_uiPanelName.clear();
#endif
            GameObject::OnDestroy();
        }

        /// <summary>
        /// カメラの追従処理
        /// </summary>
        void MainCamera::LateUpdate()
        {
            const float dt = API::Timer().GetDeltaTime();
            if (m_camera && m_targetTransform && std::isfinite(dt) && dt > 0.0f)
            {
                UpdateFollowCamera(dt);
            }
            else if (m_camera)
            {
                if (!m_targetTransform)
                {
                    m_camera->SetVerticalFovDegrees(Component::PerspectiveCamera::DEFAULT_VERTICAL_FOV_DEG);
                }
                m_camera->SetRadialBlurWidth(0.0f);
            }

            GameObject::LateUpdate();
        }

        /// <summary>
        /// 追従対象を設定し、速度と空転の取得に使う剛体と車を一度だけ検索する。
        /// 対象のRigidbodyを追加・交換した場合は、同じTransformで再度呼び出す。
        /// </summary>
        /// <param name="target">追従対象のTransform。nullptrで追従を解除する。</param>
        void MainCamera::SetTarget(my::observer_ptr<Component::Transform> target)
        {
            m_targetTransform = target;
            m_targetRigidbody.reset();
            m_targetCar.reset();
            m_followInitialized = false;

            if (!target)
            {
                return;
            }

            if (const auto owner = target->GetOwner())
            {
                m_targetRigidbody = owner->FindComponent<Component::Rigidbody>();
                if (owner->GetTypeInfo().is_derived_from(Car::s_typeInfo))
                {
                    m_targetCar = static_cast<Car*>(owner.get());
                }
            }
        }

        /// <summary>
        /// 追従状態、カメラ位置、注視点を更新し、必要に応じて追従履歴を初期化する内部関数
        /// </summary>
        /// <param name="dt">前フレームからの経過時間（秒）</param>
        void MainCamera::UpdateFollowCamera(float dt)
        {
            const auto targetPos    = m_targetTransform->GetPosition();
            const float direction   = DirectX::XMConvertToRadians(m_targetTransform->GetRotation().y);
            // 車体の前方ベクトルから縦勾配を推定する。停車中や後退中も同じ符号になる。
            const auto forward     = m_targetTransform->GetForward();
            const float limit      = DirectX::XMConvertToRadians(MAX_SLOPE_DEG);
            const float slope      = std::clamp(std::atan2(forward.y, std::hypot(forward.x, forward.z)), -limit, limit);
            const auto displacement = targetPos - m_previousTargetPosition;
            if (!m_followInitialized || dt > RESET_FRAME_TIME || displacement.LengthSquared() > TELEPORT_DISTANCE * TELEPORT_DISTANCE)
            {
                ResetFollowCamera(targetPos, direction);
                m_followSlope = slope;
            }
            else
            {
                const auto velocity = GetFollowVelocity(displacement, dt);
                UpdateFollowState(targetPos, velocity, direction, dt);
                m_followSlope += (slope - m_followSlope) * FollowAlpha(SLOPE_RESPONSE, dt);
            }

            if (IsManualViewEnabled())
            {
                UpdateManualView((std::min)(dt, RESET_FRAME_TIME));
            }
            UpdateCameraPosition(targetPos);
            UpdateLookAt(targetPos, (std::min)(dt, RESET_FRAME_TIME));

            // 発進時の揺れは追従履歴に残さず、カメラと注視点を同じ量だけ動かす。
            const auto shake = UpdateLaunchShake(dt);
            m_pTransform->Translate(shake);
            m_camera->SetLookAt(m_smoothedLookAt + shake);
            m_previousTargetPosition = targetPos;

            // 発進時と最高速付近では画角の変化を緩やかにする。
            constexpr float baseFov = Component::PerspectiveCamera::DEFAULT_VERTICAL_FOV_DEG;
            const float fovRatio = std::clamp(m_groundSpeedKmh / FULL_FOV_SPEED_KMH, 0.0f, 1.0f);
            const float fovBlend = fovRatio * fovRatio * (3.0f - 2.0f * fovRatio);
            const float fov = baseFov + (HIGH_SPEED_FOV_DEG - baseFov) * fovBlend;
            m_camera->SetVerticalFovDegrees(fov);

            const float speedKmh = m_forwardSpeed * 3.6f;
            const float t        = std::clamp((speedKmh - m_settings.blurStartKmh) / (m_settings.blurFullKmh - m_settings.blurStartKmh), 0.0f, 1.0f);
            const float strength = t * t * (3.0f - 2.0f * t);
            m_camera->SetRadialBlurWidth(m_settings.blurMaxWidth * strength * (1.0f - m_manualBlend));
        }

        /// <summary>
        /// ターゲットの現在位置と向きを基準に追従履歴を初期化する
        /// </summary>
        /// <param name="targetPos">追従対象のワールド座標</param>
        /// <param name="direction">追従対象の水平方向の向き（ラジアン。0で+Z方向）</param>
        void MainCamera::ResetFollowCamera(const DSMath::Vector3& targetPos, float direction)
        {
            // 走行中に追従を再開しても、停止状態からの急加速として扱わない。
            const auto velocity       = GetFollowVelocity(DSMath::Vector3::Zero, 0.0f);
            m_followDirection         = direction;
            m_forwardSpeed            = 0.0f;
            m_groundSpeedKmh          = std::hypot(velocity.x, velocity.z) * 3.6f;
            m_groundSpeedRate         = 0.0f;
            m_stationaryOrigin        = targetPos;
            m_stationaryTime          = STOP_CONFIRM_TIME;
            m_directionVelocity       = 0.0f;
            m_cruiseForwardSpeed      = 0.0f;
            m_followDistance          = m_settings.tpsDistance;
            m_distanceVelocity        = 0.0f;
            m_lookAhead               = m_settings.lookAheadBase;
            m_lookAheadVelocity       = 0.0f;
            m_previousTargetDirection = direction;
            m_turnRate                = 0.0f;
            m_turnLookOffset          = 0.0f;
            m_turnLookVelocity        = 0.0f;
            m_followHeight            = targetPos.y;
            m_verticalSpeed           = velocity.y;
            m_verticalSpringOffset    = 0.0f;
            m_verticalSpringVelocity  = m_verticalSpeed;
            m_launchShakeTime         = 0.0f;
            m_launchShakeStrength     = 0.0f;
            m_wasDrivingForward       = m_targetCar && m_targetCar->GetDriveState() == State::CarDriveState::State::Forward;
            m_manualYaw               = 0.0f;
            m_manualElevation         = 0.0f;
            m_manualBlend             = 0.0f;
            m_previousStickYaw        = 0.0f;
            m_manualTargetYaw         = 0.0f;
            m_stickActive             = false;
            m_followInitialized = true;
        }

        /// <summary>
        /// 描画フレームに物理更新が何回含まれても、同じ時点の車体速度を使う。
        /// </summary>
        /// <param name="displacement">前回の描画からの移動量。剛体を使えない場合に参照する。</param>
        /// <param name="dt">描画の経過時間。初期化時は0を指定する。</param>
        DSMath::Vector3 MainCamera::GetFollowVelocity(const DSMath::Vector3& displacement, float dt)
        {
            // 追従中に有効状態やKinematic設定が変わるため、使用可否は毎回確認する。
            if (m_targetRigidbody && m_targetRigidbody->IsActiveInHierarchy() && !m_targetRigidbody->IsKinematic())
            {
                const auto velocity = m_targetRigidbody->GetVelocity();
                if (std::isfinite(velocity.x) && std::isfinite(velocity.y) && std::isfinite(velocity.z))
                {
                    return velocity;
                }
            }

            // Transformを直接動かす演出用ターゲットにも対応する。
            return dt > 0.0f ? displacement / dt : DSMath::Vector3::Zero;
        }

        /// <summary>
        /// 共通の速度から、回り込み角度、追従距離、画角と発進時の揺れに使う車速、高さを更新する。
        /// </summary>
        /// <param name="targetPos">追従対象のワールド座標</param>
        /// <param name="velocity">追従対象のワールド速度 [m/s]</param>
        /// <param name="direction">追従対象の水平方向の向き（ラジアン。0で+Z方向）</param>
        /// <param name="dt">前フレームからの経過時間（秒）</param>
        void MainCamera::UpdateFollowState(const DSMath::Vector3& targetPos, const DSMath::Vector3& velocity, float direction, float dt)
        {
            const DSMath::Vector3 vehicleForward(std::sin(direction), 0.0f, std::cos(direction));
            const float forwardSpeed = velocity.Dot(vehicleForward);
            m_forwardSpeed += (forwardSpeed - m_forwardSpeed) * FollowAlpha(m_settings.speedResponse, dt);

            // 横滑り・後退を含む水平速度を臨界減衰で追従する。上下の速度は画角や発進時の揺れに含めない。
            // 一次の指数補間に近い追従遅れになるよう、二次系の応答を2倍にする。
            const float groundSpeedKmh = std::hypot(velocity.x, velocity.z) * 3.6f;
            SmoothFollow(groundSpeedKmh, 2.0f * m_settings.speedResponse, dt, m_groundSpeedKmh, m_groundSpeedRate);

            // ±180度をまたぐときも短い方向へ回り込む。
            const float directionDelta = std::atan2(std::sin(direction - m_followDirection), std::cos(direction - m_followDirection));
            SmoothFollow(m_followDirection + directionDelta, m_settings.followDirection, dt, m_followDirection, m_directionVelocity);
            m_followDirection = std::atan2(std::sin(m_followDirection), std::cos(m_followDirection));

            UpdateTurnLook(direction, dt);
            UpdateFollowDistance(targetPos, dt);

            UpdateFollowHeight(targetPos.y, velocity.y, dt);
        }

        /// <summary>
        /// 車体の旋回角速度から、旋回側へ寄せる注視点の横ずれ量を滑らかに更新する内部関数
        /// </summary>
        /// <param name="direction">追従対象の水平方向の向き（ラジアン。0で+Z方向）</param>
        /// <param name="dt">前フレームからの経過時間（秒）</param>
        void MainCamera::UpdateTurnLook(float direction, float dt)
        {
            // 角度の±180度の境界でも、差分は短い方向から求める。
            const float delta         = std::atan2(std::sin(direction - m_previousTargetDirection), std::cos(direction - m_previousTargetDirection));
            m_previousTargetDirection = direction;
            const float rawRate       = std::clamp(delta / dt, -m_settings.turnRateLimit, m_settings.turnRateLimit);
            m_turnRate += (rawRate - m_turnRate) * FollowAlpha(m_settings.turnRateResponse, dt);

            // デッドゾーンの境界で寄せ量が跳ねないよう、しきい値を差し引く。
            const float rateMagnitude = (std::max)(0.0f, std::abs(m_turnRate) - m_settings.turnRateDeadZone);
            const float signedRate    = m_turnRate >= 0.0f ? rateMagnitude : -rateMagnitude;
            const float speedRatio    = std::clamp(std::abs(m_forwardSpeed) / m_settings.turnLookFullSpeed, 0.0f, 1.0f);
            const float targetOffset  = m_settings.turnLookMax * std::tanh(signedRate / m_settings.turnRateForMax) * speedRatio;
            const float response = std::abs(targetOffset) < std::abs(m_turnLookOffset) ? m_settings.turnReturnResponse : m_settings.turnLookResponse;
            SmoothFollow(targetOffset, response, dt, m_turnLookOffset, m_turnLookVelocity);
        }

        /// <summary>
        /// 巡航距離に前進加速による一時的な開きを加え、水平距離を更新する。
        /// </summary>
        void MainCamera::UpdateFollowDistance(const DSMath::Vector3& targetPos, float dt)
        {
            // 微振動による瞬間速度ではなく、一定時間同じ位置付近にいたかで停車を判定する。
            const auto offsetFromOrigin = targetPos - m_stationaryOrigin;
            if (std::hypot(offsetFromOrigin.x, offsetFromOrigin.z) > STOP_RADIUS)
            {
                m_stationaryOrigin = targetPos;
                m_stationaryTime   = 0.0f;
            }
            else
            {
                m_stationaryTime = (std::min)(m_stationaryTime + dt, STOP_CONFIRM_TIME);
            }
            const bool stopped = m_stationaryTime >= STOP_CONFIRM_TIME;
            // 巡航時の距離は、低速域から最高速まで滑らかに変化させる。
            const float speedKmh     = stopped ? 0.0f : std::abs(m_forwardSpeed) * 3.6f;
            const float speedRange   = m_settings.fullDistanceKmh - m_settings.lowSpeedKmh;
            const float ratio        = std::clamp((speedKmh - m_settings.lowSpeedKmh) / speedRange, 0.0f, 1.0f);
            const float cruiseTarget = m_settings.tpsDistance + ratio * (m_settings.maxDistance - m_settings.tpsDistance);

            // 前進速度の短期・長期の差から、車が先に出た分を連続的に加える。
            // 位置を固定する区間は設けず、等速になれば速度差は自然にゼロへ戻る。
            constexpr float CRUISE_SPEED_RESPONSE = 0.65f;  // 巡航速度が加速に追いつく速さ [1/s]
            constexpr float LAUNCH_LAG_RATIO      = 0.8f;   // 加速直後の前進量のうち距離の開きに使う割合
            const float forwardSpeed              = (std::max)(0.0f, m_forwardSpeed);
            m_cruiseForwardSpeed += (forwardSpeed - m_cruiseForwardSpeed) * FollowAlpha(CRUISE_SPEED_RESPONSE, dt);

            const float speedGain    = (std::max)(0.0f, forwardSpeed - m_cruiseForwardSpeed);
            const float opening      = LAUNCH_LAG_RATIO * speedGain / m_settings.speedResponse;
            const float launchRange  = m_settings.startFollowDistance - m_settings.tpsDistance;
            const float launchOffset = launchRange > 0.0f ? launchRange * std::tanh(opening / launchRange) : 0.0f;

            // 最高速に近づくほど発進分の余白を減らし、設定した最大距離に収束させる。
            const float targetDistance = cruiseTarget + launchOffset * (1.0f - ratio);

            // 発進時の開きも含めた最終距離をばねで追従する。物理更新の間の
            // 小さな推定速度の増減が、そのままカメラの前後移動に乗るのを防ぐ。
            SmoothFollow(targetDistance, m_settings.distanceResponse, dt, m_followDistance, m_distanceVelocity);
            m_followDistance = std::clamp(m_followDistance, m_settings.tpsDistance, m_settings.maxDistance);
        }

        /// <summary>
        /// 車体を基準にばねの変位を更新する。一定の上下速度では揺れがゼロへ収束する。
        /// </summary>
        /// <param name="targetHeight">追従対象の現在の高さ [m]</param>
        /// <param name="verticalSpeed">車体のワールド上下速度 [m/s]</param>
        /// <param name="dt">前フレームからの経過時間（秒）</param>
        void MainCamera::UpdateFollowHeight(float targetHeight, float verticalSpeed, float dt)
        {
            // 坂道を登り続ける移動と、段差や着地で起きる上下速度の変化を分ける。
            // 車体とカメラの共通移動は最後に加え、物理更新の刻みをばねに入力しない。
            m_verticalSpeed += (verticalSpeed - m_verticalSpeed) * FollowAlpha(VERTICAL_SPEED_RESPONSE, dt);

            // このフレーム中は基準速度が一定とみなし、相対変位と相対速度を解析解で進める。
            const float response  = m_settings.verticalSpringResponse;
            const float ratio     = m_settings.verticalDampingRatio;
            const float damping   = ratio * response;
            const float frequency = response * std::sqrt((std::max)(0.0f, 1.0f - ratio * ratio));
            const float offset    = m_verticalSpringOffset;
            const float velocity  = m_verticalSpringVelocity - m_verticalSpeed;
            const float decay     = std::exp(-damping * dt);
            const float cosine    = std::cos(frequency * dt);
            // 臨界減衰に近いときは sin(ωt)/ω の極限を用いる。
            const float sinOverFrequency = frequency > 1.0e-5f ? std::sin(frequency * dt) / frequency : dt;

            m_verticalSpringOffset = decay * (offset * cosine + (velocity + damping * offset) * sinOverFrequency);
            const float relativeVelocity =
                decay * (velocity * cosine - (damping * velocity + response * response * offset) * sinOverFrequency);
            m_verticalSpringVelocity = m_verticalSpeed + relativeVelocity;

            // 車に対するばねのずれを増幅して、小さな上下動も強調する。
            // 増幅後に上限を適用し、出力はばねの内部状態へ戻さない。
            const float limit = m_settings.maxVerticalOffset;
            const float shake = m_verticalSpringOffset * m_settings.verticalShakeGain;
            m_followHeight = limit > 0.0f ? targetHeight + limit * std::tanh(shake / limit) : targetHeight;
        }

        /// <summary>
        /// 発進や再加速で空転に応じて揺れを強め、速度が安定すると徐々に揺れを収める。
        /// </summary>
        /// <param name="dt">前フレームからの経過時間（秒）</param>
        /// <returns>カメラと注視点に加える変位 [m]</returns>
        DSMath::Vector3 MainCamera::UpdateLaunchShake(float dt)
        {
            constexpr float FADE_START_KMH = 40.0f;   // 車速に応じて揺れを弱め始める速度 [km/h]
            constexpr float MAX_SPEED_KMH  = 110.0f;  // 新たな揺れを加えなくなる速度 [km/h]
            constexpr float START_ACCEL    = 1.0f;    // 揺れ始める加速度 [m/s²]
            constexpr float FULL_ACCEL     = 6.0f;    // 揺れが最大になる加速度 [m/s²]
            constexpr float REACCEL_SHAKE  = 0.65f;   // アクセルを踏み直した瞬間の揺れの強さ（0～1）
            constexpr float FULL_SLIP      = 4.0f;    // 空転による揺れが最大になる前後スリップ速度 [m/s]
            constexpr float MAX_SHAKE      = 0.06f;   // 上下の最大振幅 [m]
            constexpr float RISE_RESPONSE  = 18.0f;   // 加速に合わせて揺れを強める速さ [1/s]
            constexpr float DECAY_RESPONSE = 3.0f;    // 揺れが収まる速さ [1/s]

            // 車速はスピードメーターと同じ車体基準の平面速度、加速度は平滑化した水平速度の変化率を使う。
            const bool drivingForward = m_targetCar && m_targetCar->GetDriveState() == State::CarDriveState::State::Forward;
            const float acceleration  = m_groundSpeedRate / 3.6f;
            const bool canShake       = drivingForward && (!m_wasDrivingForward || acceleration > START_ACCEL);
            const float speedKmh      = canShake ? m_targetCar->CalculatePlanarSpeedMps() * 3.6f : 0.0f;
            float target              = 0.0f;
            if (canShake && speedKmh < MAX_SPEED_KMH && m_targetCar->CountGroundedWheels() > 0)
            {
                const float speedRatio = std::clamp((speedKmh - FADE_START_KMH) / (MAX_SPEED_KMH - FADE_START_KMH), 0.0f, 1.0f);
                const float speedFade  = 1.0f - speedRatio * speedRatio * (3.0f - 2.0f * speedRatio);

                // 再加速では車速の変化が現れる前に一度だけ揺らす。停止からの発進は加速度に合わせる。
                if (!m_wasDrivingForward)
                {
                    const float movingRatio = std::clamp(speedKmh / FADE_START_KMH, 0.0f, 1.0f);
                    m_launchShakeStrength   = (std::max)(m_launchShakeStrength, REACCEL_SHAKE * movingRatio * speedFade);
                }

                // 接地していない車輪のスリップ速度は0。駆動方向に空転した分だけを拾う。
                float slip = 0.0f;
                for (const auto& wheel : m_targetCar->GetWheels())
                {
                    if (wheel)
                    {
                        slip = (std::max)(slip, wheel->GetState().longitudinalSlip);
                    }
                }

                const float accelRatio = std::clamp((acceleration - START_ACCEL) / (FULL_ACCEL - START_ACCEL), 0.0f, 1.0f);
                const float slipRatio  = std::clamp(slip / FULL_SLIP, 0.0f, 1.0f);
                target                 = speedFade * accelRatio * std::lerp(0.6f, 1.0f, slipRatio);
            }
            m_wasDrivingForward = drivingForward;

            const float response = target > m_launchShakeStrength ? RISE_RESPONSE : DECAY_RESPONSE;
            m_launchShakeStrength += (target - m_launchShakeStrength) * FollowAlpha(response, dt);
            if (target == 0.0f && m_launchShakeStrength < 0.001f)
            {
                m_launchShakeTime     = 0.0f;
                m_launchShakeStrength = 0.0f;
                return DSMath::Vector3::Zero;
            }

            m_launchShakeTime += dt;
            const float amplitude = MAX_SHAKE * m_launchShakeStrength * (1.0f - m_manualBlend);
            const auto shake      = Math::CalculateLaunchShake(m_launchShakeTime, amplitude);
            return GetSlopeOffset(shake.x, shake.y, 0.0f);
        }

        /// <summary>
        /// 右スティックの方向に応じて周回角度と仰角を更新する内部関数
        /// </summary>
        /// <param name="dt">前フレームからの経過時間（秒）</param>
        void MainCamera::UpdateManualView(float dt)
        {
            const auto stick            = API::Input().IsRightAnalogStick();
            const float magnitude       = std::sqrt(stick.x * stick.x + stick.y * stick.y);
            const bool active           = magnitude > (m_stickActive ? STICK_RELEASE_ZONE : STICK_DEAD_ZONE);
            const float targetYaw       = active ? std::atan2(stick.x, stick.y) : 0.0f;
            const float strength        = std::clamp((magnitude - STICK_DEAD_ZONE) / (1.0f - STICK_DEAD_ZONE), 0.0f, 1.0f);
            const float targetElevation = active ? MANUAL_ELEVATION * (std::max)(0.0f, stick.y / magnitude) * strength : 0.0f;
            const float inputDelta      = std::atan2(std::sin(targetYaw - m_previousStickYaw), std::cos(targetYaw - m_previousStickYaw));

            if (active)
            {
                // カメラとの最短角度を毎回選び直すと、追従が180度以上遅れた瞬間に逆回転する。
                // 入力同士の角度差を積算し、周回中の回転方向を維持する。
                m_manualTargetYaw = m_stickActive ? m_manualTargetYaw + inputDelta
                                                  : m_manualYaw + std::atan2(std::sin(targetYaw - m_manualYaw), std::cos(targetYaw - m_manualYaw));
                // 上限速度を超えて何周も入力された場合、余分な周回だけを捨てる。
                // 目標の向きと回転方向は保ち、入力を止めた後に何周も回り続けることを防ぐ。
                const float pendingYaw = m_manualTargetYaw - m_manualYaw;
                if (std::abs(pendingYaw) > DirectX::XM_2PI)
                {
                    const float excessTurns = std::trunc(pendingYaw / DirectX::XM_2PI) * DirectX::XM_2PI;
                    m_manualTargetYaw -= excessTurns;
                }
            }
            else if (m_stickActive)
            {
                // 離した瞬間に周回の履歴を捨て、最短経路で通常視点へ戻す。
                m_manualYaw       = std::atan2(std::sin(m_manualYaw), std::cos(m_manualYaw));
                m_manualTargetYaw = 0.0f;
            }
            const bool snapToFront = active && stick.y < -STICK_DEAD_ZONE && std::abs(stick.x) < -stick.y * 0.25f && !m_stickActive;
            if (snapToFront)
            {
                m_manualYaw       = m_manualTargetYaw;
                m_manualElevation = 0.0f;
                m_manualBlend     = 1.0f;
            }
            else
            {
                const float alpha   = FollowAlpha(MANUAL_VIEW_RESPONSE, dt);
                const float delta   = m_manualTargetYaw - m_manualYaw;
                const float maxStep = DirectX::XMConvertToRadians(MANUAL_MAX_ROTATION_SPEED_DEG) * dt;
                // 補間後の回転量を制限するため、応答係数や入力速度を上げても上限を超えない。
                // 上下と左右の合成角速度にも同じ上限を適用する。
                const float yawStep       = delta * alpha;
                const float elevationStep = (targetElevation - m_manualElevation) * alpha;
                const float stepLength    = std::sqrt(yawStep * yawStep + elevationStep * elevationStep);
                const float stepScale     = stepLength > maxStep ? maxStep / stepLength : 1.0f;
                m_manualYaw += yawStep * stepScale;
                m_manualElevation += elevationStep * stepScale;
                m_manualBlend += ((active ? 1.0f : 0.0f) - m_manualBlend) * alpha;
                if (!active && std::abs(m_manualYaw) < 0.001f && m_manualBlend < 0.001f
                    && std::hypot(m_manualYaw, m_manualElevation) + stepLength * stepScale <= maxStep)
                {
                    m_manualYaw       = 0.0f;
                    m_manualElevation = 0.0f;
                    m_manualBlend     = 0.0f;
                }
            }
            if (active)
            {
                // 長時間回しても値が肥大化しないよう、現在角と目標角から同じ周回数を引く。
                const float turns = std::floor((m_manualYaw + DirectX::XM_PI) / DirectX::XM_2PI) * DirectX::XM_2PI;
                m_manualYaw -= turns;
                m_manualTargetYaw -= turns;
            }
            m_previousStickYaw = targetYaw;
            m_stickActive      = active;
        }

        /// <summary>
        /// 更新済みの回り込み角度、追従距離、高さからカメラの位置を設定する内部関数
        /// </summary>
        /// <param name="targetPos">追従対象のワールド座標</param>
        void MainCamera::UpdateCameraPosition(const DSMath::Vector3& targetPos)
        {
            // 上り坂では前方の路面が視界に入りにくいため、傾きに応じて視点を持ち上げる。
            // m_followSlope は既に滑らかに追従しているので、平地や下り坂（0以下）では追加しない。
            const float uphillElevation = (std::min)(UPHILL_MAX_ELEVATION, UPHILL_ELEVATION_RATIO * (std::max)(0.0f, m_followSlope));
            const float elevation       = m_manualElevation + uphillElevation;

            // 右入力で正の角度を加え、車の後ろから見て左側へ回り込む。
            const float height   = m_settings.tpsHeight - m_settings.tpsLookHeight;
            const float distance = m_followDistance * std::cos(elevation) - height * std::sin(elevation);
            const float up       = m_settings.tpsLookHeight + m_followDistance * std::sin(elevation) + height * std::cos(elevation);

            const DSMath::Vector3 origin(targetPos.x, m_followHeight, targetPos.z);
            const auto offset = GetSlopeOffset(-distance * std::sin(m_manualYaw), up, -distance * std::cos(m_manualYaw));
            m_pTransform->SetPosition(origin + offset);
        }

        /// <summary>
        /// 前方の先読み距離と旋回側への横ずれ量から注視点を計算する内部関数
        /// </summary>
        /// <param name="targetPos">追従対象のワールド座標</param>
        /// <param name="dt">前フレームからの経過時間（秒）</param>
        void MainCamera::UpdateLookAt(const DSMath::Vector3& targetPos, float dt)
        {
            const float targetLookAhead =
                std::clamp(m_settings.lookAheadBase + m_forwardSpeed * m_settings.lookAheadTime, 0.0f, m_settings.lookAheadMax);
            SmoothFollow(targetLookAhead, m_settings.lookResponse, dt, m_lookAhead, m_lookAheadVelocity);
            // カメラと同じ基準で先読み点を配置する。手動視点では先読みと旋回の横ずれを弱める。
            const float blend = 1.0f - m_manualBlend;
            const DSMath::Vector3 origin(targetPos.x, m_followHeight, targetPos.z);
            m_smoothedLookAt = origin + GetSlopeOffset(m_turnLookOffset * blend, m_settings.tpsLookHeight, m_lookAhead * blend);
        }

        /// <summary>
        /// 平地での右・上・前方向のオフセットを、車の前後の傾きに合わせて回転する。
        /// </summary>
        DSMath::Vector3 MainCamera::GetSlopeOffset(float right, float up, float forward) const
        {
            const float sinSlope   = std::sin(m_followSlope);
            const float cosSlope   = std::cos(m_followSlope);
            const float horizontal = forward * cosSlope - up * sinSlope;
            const float height     = forward * sinSlope + up * cosSlope;
            const float sinYaw     = std::sin(m_followDirection);
            const float cosYaw     = std::cos(m_followDirection);
            return {right * cosYaw + horizontal * sinYaw, height, horizontal * cosYaw - right * sinYaw};
        }

#ifdef _DEBUG
        /// <summary>
        /// カメラの設定をImGuiで描画する
        /// </summary>
        void MainCamera::DrawSettingsImGui()
        {
            ImGui::SetNextWindowSize(ImVec2(720.0f, 740.0f), ImGuiCond_FirstUseEver);
            ImGui::SetNextWindowSizeConstraints(ImVec2(560.0f, 480.0f), ImVec2(FLT_MAX, FLT_MAX));
            if (!ImGui::Begin(m_uiPanelName.c_str()))
            {
                ImGui::End();
                return;
            }

            const Data::CameraSettings defaults;
            const auto countChanges = [this]()
            {
                int count = 0;
                for (const auto& field : Data::CAMERA_SETTING_FIELDS)
                {
                    count += m_settings.*field.member != m_settingsBaseline.*field.member ? 1 : 0;
                }
                return count;
            };
            const auto help = [](const char* text)
            {
                if (ImGui::IsItemHovered())
                {
                    ImGui::BeginTooltip();
                    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 28.0f);
                    ImGui::TextUnformatted(text);
                    ImGui::PopTextWrapPos();
                    ImGui::EndTooltip();
                }
            };

            const float previousStopDistance = m_settings.tpsDistance;
            const int changeCount            = countChanges();
            m_settingsDirty                  = changeCount > 0;
            ImGui::TextColored(m_settingsDirty ? ImVec4(1.0f, 0.75f, 0.3f, 1.0f) : ImVec4(0.4f, 0.85f, 0.6f, 1.0f),
                               m_settingsDirty ? "未保存の変更：%d 項目" : "読込・保存時からの変更なし",
                               changeCount);
            ImGui::TextDisabled("変更は走行中のカメラに即時反映されます。");

            const char* groups[] = {"基本の構図", "追従", "上下の揺れ", "前方の先読み", "旋回時の注視点", "詳細設定", "速度ブラー", "すべての項目"};
            const char* descriptions[] = {"発進と同時に追従します。発進時の基準距離を広げるほど、加速した車がより前へ出ます。等速時の距離は低速時と最"
                                          "高速時の設定で決まります。",
                                          "値を大きくすると素早く追従し、小さくするとゆっくり追いつきます。",
                                          "減衰比を小さくすると揺れが残ります。揺れの倍率を 0 にすると上下のずれを無効にできます。",
                                          "先読み距離を増やすと車の前方を見ます。時間係数を増やすと速度による変化が大きくなります。",
                                          "旋回方向に注視点を寄せます。最大距離を 0 にすると無効、応答を上げると素早く動きます。",
                                          "速度推定や距離の制限を調整します。関連項目の上限は矛盾しないよう自動補正されます。",
                                          "前進速度に合わせて画面周辺をぼかします。最大のにじみ幅を 0 にすると無効になります。",
                                          "用途ごとに全項目を表示します。黄色の項目は最後の読込・保存時から変更されています。"};
            ImGui::SetNextItemWidth(210.0f);
            ImGui::Combo("調整カテゴリ", &m_settingsGroup, groups, IM_ARRAYSIZE(groups));
            ImGui::TextWrapped("%s", descriptions[m_settingsGroup]);
            ImGui::Checkbox("微調整", &m_settingsFineAdjust);
            help("数値をドラッグする際の変化量を通常の 1/10 にします。係数などの小さな値は通常時も細かく調整できます。");
            ImGui::SameLine();
            ImGui::Checkbox("スライダー", &m_settingsUseSlider);
            help("許容範囲全体をスライダーで調整します。細かな調整には数値ドラッグを使ってください。");
            ImGui::SameLine();
            ImGui::Checkbox("変更した項目のみ", &m_settingsOnlyChanged);
            ImGui::TextDisabled("数値を左右にドラッグ / Ctrl + クリックで直接入力");
            ImGui::Separator();

            // 操作ボタンを画面下に残し、項目一覧だけをスクロールする。
            const float footerHeight = ImGui::GetFrameHeightWithSpacing() * 2.0f + ImGui::GetTextLineHeightWithSpacing() * 3.0f;
            bool changed             = false;
            int visibleCount         = 0;
            if (ImGui::BeginChild("##CameraSettingsFields", ImVec2(0.0f, -footerHeight), ImGuiChildFlags_Borders))
            {
                constexpr int allGroups = IM_ARRAYSIZE(groups) - 1;
                for (int group = 0; group < allGroups; ++group)
                {
                    if (m_settingsGroup != allGroups && group != m_settingsGroup)
                    {
                        continue;
                    }

                    ImGui::PushID(group);
                    ImGui::TextUnformatted(groups[group]);
                    if (ImGui::BeginTable("##Fields", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp))
                    {
                        ImGui::TableSetupColumn("項目", ImGuiTableColumnFlags_WidthStretch, 1.1f);
                        ImGui::TableSetupColumn("調整値", ImGuiTableColumnFlags_WidthStretch, 1.0f);
                        ImGui::TableSetupColumn("戻す", ImGuiTableColumnFlags_WidthFixed, 72.0f);
                        ImGui::TableHeadersRow();

                        for (const auto& field : Data::CAMERA_SETTING_FIELDS)
                        {
                            float& value         = m_settings.*field.member;
                            const float baseline = m_settingsBaseline.*field.member;
                            if (std::string_view(field.group) != groups[group] || (m_settingsOnlyChanged && value == baseline))
                            {
                                continue;
                            }
                            ++visibleCount;
                            ImGui::PushID(field.key);
                            ImGui::TableNextRow();
                            ImGui::TableSetColumnIndex(0);
                            if (value != baseline)
                            {
                                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.75f, 0.3f, 1.0f));
                            }
                            ImGui::TextWrapped("%s", field.label);
                            if (value != baseline)
                            {
                                ImGui::PopStyleColor();
                            }
                            help("黄色は最後の読込・保存時から変更された項目です。右の『元の値』でその時点の値に戻せます。");

                            ImGui::TableSetColumnIndex(1);
                            ImGui::SetNextItemWidth(-1.0f);
                            const float step = (field.maximum <= 2.0f ? 0.001f : 0.01f) * (m_settingsFineAdjust ? 0.1f : 1.0f);
                            if (m_settingsUseSlider)
                            {
                                changed |= ImGui::SliderFloat("##Value", &value, field.minimum, field.maximum, "%.4f", ImGuiSliderFlags_AlwaysClamp);
                            }
                            else
                            {
                                changed |=
                                    ImGui::DragFloat("##Value", &value, step, field.minimum, field.maximum, "%.4f", ImGuiSliderFlags_AlwaysClamp);
                            }
                            ImGui::TextDisabled("初期値 %.3f / 元 %.3f", defaults.*field.member, baseline);
                            if (ImGui::IsItemHovered())
                            {
                                ImGui::SetTooltip("許容範囲：%.4f ～ %.4f", field.minimum, field.maximum);
                            }

                            ImGui::TableSetColumnIndex(2);
                            ImGui::BeginDisabled(value == baseline);
                            if (ImGui::SmallButton("元の値"))
                            {
                                value   = baseline;
                                changed = true;
                            }
                            ImGui::EndDisabled();
                            if (ImGui::SmallButton("初期値"))
                            {
                                value   = defaults.*field.member;
                                changed = true;
                            }
                            ImGui::PopID();
                        }
                        ImGui::EndTable();
                    }
                    ImGui::Spacing();
                    ImGui::PopID();
                }
                if (visibleCount == 0)
                {
                    ImGui::TextWrapped("このカテゴリには変更した項目がありません。");
                }
            }
            ImGui::EndChild();

            if (changed)
            {
                m_settings = Data::CameraSettingsIO::Sanitize(m_settings);
                if (m_followInitialized && m_targetTransform && m_stationaryTime >= STOP_CONFIRM_TIME
                    && previousStopDistance != m_settings.tpsDistance)
                {
                    // 停車中の調整はその場で表示し、次の発進もこの距離から始める。
                    const auto targetPos = m_targetTransform->GetPosition();
                    m_followDistance     = m_settings.tpsDistance;
                    m_distanceVelocity   = 0.0f;
                    UpdateCameraPosition(targetPos);
                }
                m_settingsMessage = "変更を反映しました。距離などの関連する上限値は必要に応じて補正されます。";
            }
            m_settingsDirty = countChanges() > 0;

            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.12f, 0.42f, 0.55f, 1.0f));
            if (ImGui::Button("設定を保存", ImVec2(140.0f, 0.0f)))
            {
                if (Data::CameraSettingsIO::Save(m_settings, m_settingsMessage))
                {
                    m_settingsBaseline = m_settings;
                    m_settingsDirty    = false;
                }
            }
            ImGui::PopStyleColor();
            ImGui::SameLine();
            if (ImGui::Button("ファイルを再読込"))
            {
                ImGui::OpenPopup("設定の再読込");
            }
            ImGui::SameLine();
            if (ImGui::Button("すべて初期値に戻す"))
            {
                ImGui::OpenPopup("初期値へのリセット");
            }

            if (ImGui::BeginPopupModal("設定の再読込", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::TextUnformatted("現在の調整を破棄し、保存済みのファイルを読み込みますか？");
                if (ImGui::Button("読み込む"))
                {
                    if (Data::CameraSettingsIO::Load(m_settings, m_settingsMessage))
                    {
                        m_settingsBaseline  = m_settings;
                        m_settingsDirty     = false;
                        m_followInitialized = false;
                    }
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("キャンセル"))
                {
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }
            if (ImGui::BeginPopupModal("初期値へのリセット", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::TextUnformatted("すべての項目を初期値に戻しますか？ 保存するまでファイルは変わりません。");
                if (ImGui::Button("初期値に戻す"))
                {
                    m_settings          = defaults;
                    m_settingsDirty     = countChanges() > 0;
                    m_followInitialized = false;
                    m_settingsMessage   = "すべて初期値に戻しました。保存すると次回起動時にも反映されます。";
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("キャンセル"))
                {
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }

            ImGui::TextWrapped("%s", m_settingsMessage.c_str());
            ImGui::TextDisabled("保存先：Assets/JSON/MainCameraSettings.json");
            ImGui::End();
        }
#endif
    }  // namespace Object
}  // namespace Game
