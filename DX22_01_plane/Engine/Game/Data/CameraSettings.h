#pragma once

#include <array>

namespace Game
{
    namespace Data
    {
        /// <summary>
        /// カメラの調整値をまとめた構造体
        /// </summary>
        struct CameraSettings
        {
            float tpsDistance            = 7.5f;    // 通常時の車との水平距離
            float tpsHeight              = 4.0f;    // 追従基準からのカメラの高さ
            float tpsLookHeight          = 3.0f;    // 追従基準からの注視点の高さ
            float distanceResponse       = 7.0f;    // 距離の追従応答（大きいほど速い）
            float verticalSpringResponse = 8.0f;    // 上下ばねの応答（正の値。大きいほど速い）
            float verticalDampingRatio   = 0.5f;    // 上下ばねの減衰比（0より大きく1未満。小さいほど揺れる）
            float followDirection        = 5.0f;    // 回り込み角度の追従応答
            float lookResponse           = 8.0f;    // 前方への先読み距離の追従応答
            float lagSpeedResponse       = 1.8f;    // カメラが車の速度に追いつく速さ（小さいほど遅れる）
            float forwardLagTime         = 0.18f;   // 速度差を前後方向の遅れ距離へ変換する係数
            float forwardLagMax          = 1.5f;    // 加速時に追加する遅れ距離の上限
            float speedResponse          = 4.0f;    // 推定速度の平滑化応答
            float lookAheadBase          = 1.5f;    // 停止時の前方先読み距離
            float lookAheadTime          = 0.12f;   // 速度から先読み距離を求める係数
            float lookAheadMax           = 5.0f;    // 前方先読み距離の上限
            float distancePerSpeed       = 0.025f;  // 速度に応じて目標距離を増やす係数
            float distanceExtraMax       = 0.5f;    // 速度による目標距離の追加上限
            float maxDistance            = 9.0f;    // 目標水平距離の上限
            float distanceSoftStart      = 7.5f;    // 目標距離の伸びを抑え始める距離
            float verticalShakeGain      = 1.4f;    // 車に対する上下のずれを増幅する倍率（0以上、1で従来どおり）
            float maxVerticalOffset      = 1.5f;    // 車の高さから離れる上下幅の上限（正の値）
            float turnLookMax            = 3.5f;    // 旋回側へ注視点をずらす最大距離（0で無効）
            float turnRateForMax         = 1.2f;    // 最大寄せ量の基準となる旋回角速度（ラジアン／秒）
            float turnRateLimit          = 3.0f;    // 角速度推定の急変を抑える入力上限（ラジアン／秒）
            float turnRateDeadZone       = 0.03f;   // 小さな向きの揺れを無視する角速度（ラジアン／秒）
            float turnRateResponse       = 8.0f;    // 推定した旋回角速度の平滑化応答
            float turnLookResponse       = 7.0f;    // 注視点を旋回側へ寄せる応答
            float turnReturnResponse     = 5.0f;    // 注視点を中央へ戻す応答
            float turnLookFullSpeed      = 3.0f;    // 旋回演出が十分に効く水平速度（低速では弱める）
        };

        /// <summary>
        /// UI・保存・検証で共通に使用する項目定義をまとめた構造体
        /// </summary>
        struct CameraSettingField
        {
            const char* key;
            const char* label;
            const char* group;
            float CameraSettings::* member;
            float minimum;
            float maximum;
        };

        // UI・保存・検証で共通に使用する項目定義
        inline constexpr std::array<CameraSettingField, 29> CAMERA_SETTING_FIELDS {{
            {"tpsDistance", "通常時の車との水平距離", "基本の構図", &CameraSettings::tpsDistance, 0.01f, 30.0f},
            {"tpsHeight", "追従基準からのカメラの高さ", "基本の構図", &CameraSettings::tpsHeight, -10.0f, 30.0f},
            {"tpsLookHeight",
             "追従基準からの注視点の高さ",
             "基本の構図",
             &CameraSettings::tpsLookHeight,
             -10.0f,
             30.0f},
            {"distanceResponse", "距離の追従応答", "追従", &CameraSettings::distanceResponse, 0.01f, 30.0f},
            {"verticalSpringResponse",
             "上下ばねの応答",
             "上下の揺れ",
             &CameraSettings::verticalSpringResponse,
             0.01f,
             30.0f},
            {"verticalDampingRatio",
             "上下ばねの減衰比",
             "上下の揺れ",
             &CameraSettings::verticalDampingRatio,
             0.01f,
             0.99f},
            {"followDirection", "回り込み角度の追従応答", "追従", &CameraSettings::followDirection, 0.01f, 30.0f},
            {"lookResponse",
             "前方への先読み距離の追従応答",
             "前方の先読み",
             &CameraSettings::lookResponse,
             0.01f,
             30.0f},
            {"lagSpeedResponse",
             "カメラが車の速度に追いつく速さ",
             "加速時の遅れ",
             &CameraSettings::lagSpeedResponse,
             0.01f,
             30.0f},
            {"forwardLagTime",
             "速度差を前後方向の遅れ距離へ変換する係数",
             "加速時の遅れ",
             &CameraSettings::forwardLagTime,
             0.0f,
             2.0f},
            {"forwardLagMax",
             "加速時に追加する遅れ距離の上限",
             "加速時の遅れ",
             &CameraSettings::forwardLagMax,
             0.0f,
             30.0f},
            {"speedResponse", "推定速度の平滑化応答", "詳細設定", &CameraSettings::speedResponse, 0.01f, 30.0f},
            {"lookAheadBase", "停止時の前方先読み距離", "前方の先読み", &CameraSettings::lookAheadBase, 0.0f, 30.0f},
            {"lookAheadTime",
             "速度から先読み距離を求める係数",
             "前方の先読み",
             &CameraSettings::lookAheadTime,
             0.0f,
             2.0f},
            {"lookAheadMax", "前方先読み距離の上限", "前方の先読み", &CameraSettings::lookAheadMax, 0.0f, 30.0f},
            {"distancePerSpeed",
             "速度に応じて目標距離を増やす係数",
             "詳細設定",
             &CameraSettings::distancePerSpeed,
             0.0f,
             2.0f},
            {"distanceExtraMax",
             "速度による目標距離の追加上限",
             "詳細設定",
             &CameraSettings::distanceExtraMax,
             0.0f,
             30.0f},
            {"maxDistance", "目標水平距離の上限", "詳細設定", &CameraSettings::maxDistance, 0.1f, 100.0f},
            {"distanceSoftStart",
             "目標距離の伸びを抑え始める距離",
             "詳細設定",
             &CameraSettings::distanceSoftStart,
             0.0f,
             99.0f},
            {"verticalShakeGain",
             "車に対する上下のずれを増幅する倍率",
             "上下の揺れ",
             &CameraSettings::verticalShakeGain,
             0.0f,
             5.0f},
            {"maxVerticalOffset",
             "車の高さから離れる上下幅の上限",
             "上下の揺れ",
             &CameraSettings::maxVerticalOffset,
             0.01f,
             30.0f},
            {"turnLookMax",
             "旋回側へ注視点をずらす最大距離",
             "旋回時の注視点",
             &CameraSettings::turnLookMax,
             0.0f,
             30.0f},
            {"turnRateForMax",
             "最大寄せ量の基準となる旋回角速度",
             "詳細設定",
             &CameraSettings::turnRateForMax,
             0.01f,
             30.0f},
            {"turnRateLimit",
             "角速度推定の急変を抑える入力上限",
             "詳細設定",
             &CameraSettings::turnRateLimit,
             0.01f,
             30.0f},
            {"turnRateDeadZone",
             "小さな向きの揺れを無視する角速度",
             "詳細設定",
             &CameraSettings::turnRateDeadZone,
             0.0f,
             30.0f},
            {"turnRateResponse",
             "推定した旋回角速度の平滑化応答",
             "詳細設定",
             &CameraSettings::turnRateResponse,
             0.01f,
             30.0f},
            {"turnLookResponse",
             "注視点を旋回側へ寄せる応答",
             "旋回時の注視点",
             &CameraSettings::turnLookResponse,
             0.01f,
             30.0f},
            {"turnReturnResponse",
             "注視点を中央へ戻す応答",
             "旋回時の注視点",
             &CameraSettings::turnReturnResponse,
             0.01f,
             30.0f},
            {"turnLookFullSpeed",
             "旋回演出が十分に効く水平速度",
             "詳細設定",
             &CameraSettings::turnLookFullSpeed,
             0.01f,
             30.0f},
        }};
    }  // namespace Data
}  // namespace Game
