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
            float blurStartKmh           = 60.0f;   // ブラーがかかり始める速度 [km/h]
            float blurFullKmh            = 120.0f;  // ブラーが最大になる速度 [km/h]
            float blurMaxWidth           = 0.025f;  // ブラーの最大幅（中心からの距離に対する割合）
            float tpsDistance            = 9.5f;    // 低速走行時の水平距離
            float startFollowDistance    = 11.0f;   // 低速からの加速でカメラと車が開く距離の目安
            float lowSpeedKmh            = 5.0f;    // 低速時の距離を保つ速度上限 [km/h]
            float fullDistanceKmh        = 120.0f;  // 最高速時の距離に達する基準速度 [km/h]
            float tpsHeight              = 4.0f;    // 追従基準からのカメラの高さ
            float tpsLookHeight          = 3.0f;    // 追従基準からの注視点の高さ
            float distanceResponse       = 7.0f;    // 距離の追従応答（大きいほど速い）
            float verticalSpringResponse = 8.0f;    // 上下ばねの応答（正の値。大きいほど速い）
            float verticalDampingRatio   = 0.5f;    // 上下ばねの減衰比（0より大きく1未満。小さいほど揺れる）
            float followDirection        = 5.0f;    // 回り込み角度の追従応答
            float lookResponse           = 8.0f;    // 前方への先読み距離の追従応答
            float speedResponse          = 4.0f;    // 推定速度の平滑化応答
            float lookAheadBase          = 1.5f;    // 停止時の前方先読み距離
            float lookAheadTime          = 0.12f;   // 速度から先読み距離を求める係数
            float lookAheadMax           = 5.0f;    // 前方先読み距離の上限
            float maxDistance            = 13.0f;   // 最高速時の水平距離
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
            {"blurStartKmh", "ブラー開始速度 (km/h)", "速度ブラー", &CameraSettings::blurStartKmh, 0.0f, 299.0f},
            {"blurFullKmh", "最大効果の速度 (km/h)", "速度ブラー", &CameraSettings::blurFullKmh, 1.0f, 300.0f},
            {"blurMaxWidth", "最大のにじみ幅（中心からの距離に対する割合）", "速度ブラー", &CameraSettings::blurMaxWidth, 0.0f, 0.1f},
            {"tpsDistance", "低速時のカメラ距離", "基本の構図", &CameraSettings::tpsDistance, 0.01f, 500.0f},
            {"startFollowDistance", "発進時の基準距離", "基本の構図", &CameraSettings::startFollowDistance, 0.01f, 500.0f},
            {"maxDistance", "最高速時のカメラ距離", "基本の構図", &CameraSettings::maxDistance, 0.01f, 500.0f},
            {"lowSpeedKmh", "低速域の上限 (km/h)", "基本の構図", &CameraSettings::lowSpeedKmh, 0.0f, 499.0f},
            {"fullDistanceKmh", "距離計算の最高速度 (km/h)", "基本の構図", &CameraSettings::fullDistanceKmh, 1.0f, 500.0f},
            {"tpsHeight", "追従基準からのカメラの高さ", "基本の構図", &CameraSettings::tpsHeight, -10.0f, 30.0f},
            {"tpsLookHeight", "追従基準からの注視点の高さ", "基本の構図", &CameraSettings::tpsLookHeight, -10.0f, 30.0f},
            {"distanceResponse", "距離の追従応答", "追従", &CameraSettings::distanceResponse, 0.01f, 30.0f},
            {"verticalSpringResponse", "上下ばねの応答", "上下の揺れ", &CameraSettings::verticalSpringResponse, 0.01f, 30.0f},
            {"verticalDampingRatio", "上下ばねの減衰比", "上下の揺れ", &CameraSettings::verticalDampingRatio, 0.01f, 0.99f},
            {"followDirection", "回り込み角度の追従応答", "追従", &CameraSettings::followDirection, 0.01f, 30.0f},
            {"lookResponse", "前方への先読み距離の追従応答", "前方の先読み", &CameraSettings::lookResponse, 0.01f, 30.0f},
            {"speedResponse", "推定速度の平滑化応答", "詳細設定", &CameraSettings::speedResponse, 0.01f, 30.0f},
            {"lookAheadBase", "停止時の前方先読み距離", "前方の先読み", &CameraSettings::lookAheadBase, 0.0f, 30.0f},
            {"lookAheadTime", "速度から先読み距離を求める係数", "前方の先読み", &CameraSettings::lookAheadTime, 0.0f, 2.0f},
            {"lookAheadMax", "前方先読み距離の上限", "前方の先読み", &CameraSettings::lookAheadMax, 0.0f, 30.0f},
            {"verticalShakeGain", "車に対する上下のずれを増幅する倍率", "上下の揺れ", &CameraSettings::verticalShakeGain, 0.0f, 5.0f},
            {"maxVerticalOffset", "車の高さから離れる上下幅の上限", "上下の揺れ", &CameraSettings::maxVerticalOffset, 0.01f, 30.0f},
            {"turnLookMax", "旋回側へ注視点をずらす最大距離", "旋回時の注視点", &CameraSettings::turnLookMax, 0.0f, 30.0f},
            {"turnRateForMax", "最大寄せ量の基準となる旋回角速度", "詳細設定", &CameraSettings::turnRateForMax, 0.01f, 30.0f},
            {"turnRateLimit", "角速度推定の急変を抑える入力上限", "詳細設定", &CameraSettings::turnRateLimit, 0.01f, 30.0f},
            {"turnRateDeadZone", "小さな向きの揺れを無視する角速度", "詳細設定", &CameraSettings::turnRateDeadZone, 0.0f, 30.0f},
            {"turnRateResponse", "推定した旋回角速度の平滑化応答", "詳細設定", &CameraSettings::turnRateResponse, 0.01f, 30.0f},
            {"turnLookResponse", "注視点を旋回側へ寄せる応答", "旋回時の注視点", &CameraSettings::turnLookResponse, 0.01f, 30.0f},
            {"turnReturnResponse", "注視点を中央へ戻す応答", "旋回時の注視点", &CameraSettings::turnReturnResponse, 0.01f, 30.0f},
            {"turnLookFullSpeed", "旋回演出が十分に効く水平速度", "詳細設定", &CameraSettings::turnLookFullSpeed, 0.01f, 30.0f},
        }};
    }  // namespace Data
}  // namespace Game
