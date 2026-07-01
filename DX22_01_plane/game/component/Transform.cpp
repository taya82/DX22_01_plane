//インクルード=================================================
#include "Transform.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        Transform::Transform() :
            m_position(0.0f, 0.0f, 0.0f),
            m_scale(1.0f, 1.0f, 1.0f),
            m_rotationQ(DSMath::Quaternion::Identity),
            m_rotationEuler(0.0f, 0.0f, 0.0f)
        {}

        /// <summary>
        /// 値を指定するコンストラクタ
        /// </summary>
        /// <param name="position">設定する座標</param>
        /// <param name="scale">設定する大きさ</param>
        /// <param name="rotation">設定する角度</param>
        Transform::Transform(const DSMath::Vector3& position,
                             const DSMath::Vector3& scale,
                             const DSMath::Vector3& rotation) :
            m_position(position),
            m_scale(scale),
            m_rotationQ(DSMath::Quaternion::Identity),
            m_rotationEuler(0.0f, 0.0f, 0.0f)
        {
            SetRotation(rotation);
        }

        /// <summary>
        /// 与えられた引数の移動量を元に移動させる
        /// </summary>
        /// <param name="moveValue">移動量</param>
        void Transform::Translate(const DSMath::Vector3& moveValue)
        {
            // 与えられた引数の移動量に応じて座標を移動させる
            m_position += moveValue;
        }

        /// <summary>
        /// 与えられた引数の回転量を元に回転させる（ワールド空間を基準）
        /// </summary>
        /// <param name="axis">回転軸</param>
        /// <param name="angleDegree">回転角度</param>
        void Transform::RotateWorld(const DSMath::Vector3& axis, float angleDegree)
        {
            float radian         = DirectX::XMConvertToRadians(angleDegree);
            DSMath::Quaternion q = DSMath::Quaternion::CreateFromAxisAngle(axis, radian);

            // 現在の回転の「後」に適用
            m_rotationQ = m_rotationQ * q;
            m_rotationQ.Normalize();
            m_rotationEuler = QuaternionToEulerDegrees(m_rotationQ);
        }

        /// <summary>
        /// 与えられた引数の回転量を元に回転させる（ローカル空間を基準）
        /// </summary>
        /// <param name="axis">回転軸</param>
        /// <param name="angleDegree">回転角度</param>
        void Transform::RotateLocal(const DSMath::Vector3& axis, float angleDegree)
        {
            float radian         = DirectX::XMConvertToRadians(angleDegree);
            DSMath::Quaternion q = DSMath::Quaternion::CreateFromAxisAngle(axis, radian);

            // 現在の回転の「前」に適用
            m_rotationQ = q * m_rotationQ;
            m_rotationQ.Normalize();
            m_rotationEuler = QuaternionToEulerDegrees(m_rotationQ);
        }

        /// <summary>
        /// ワールド行列を生成して取得する
        /// </summary>
        /// <returns>ワールド行列</returns>
        DSMath::Matrix Transform::worldMatrix(bool isTransposed) const
        {
            // SRT情報作成
            DSMath::Matrix r = DSMath::Matrix::CreateFromQuaternion(m_rotationQ);
            DSMath::Matrix t = DSMath::Matrix::CreateTranslation(m_position.x, m_position.y, m_position.z);
            DSMath::Matrix s = DSMath::Matrix::CreateScale(m_scale.x, m_scale.y, m_scale.z);

            // ワールド行列を生成して返す
            return isTransposed ? (s * r * t).Transpose() : (s * r * t);
        }

        /// <summary>
        /// 角度を設定する
        /// </summary>
        /// <param name="eulerDegrees">設定する角度</param>
        void Transform::SetRotation(const DSMath::Vector3& eulerDegrees)
        {
            // オイラー角を保存
            m_rotationEuler = eulerDegrees;

            // クォータニオンを作り直して同期させる
            float pitch = DirectX::XMConvertToRadians(eulerDegrees.x);
            float yaw   = DirectX::XMConvertToRadians(eulerDegrees.y);
            float roll  = DirectX::XMConvertToRadians(eulerDegrees.z);

            m_rotationQ = DSMath::Quaternion::CreateFromYawPitchRoll(yaw, pitch, roll);
        }

        /// <summary>
        /// 角度をクォータニオンで設定する
        /// </summary>
        /// <param name="rotation">設定する回転（クォータニオン）</param>
        void Transform::SetRotation(const DSMath::Quaternion& rotation)
        {
            // クォータニオンを保存
            m_rotationQ = rotation;
            m_rotationQ.Normalize();

            // オイラー角も同期させる
            m_rotationEuler = QuaternionToEulerDegrees(m_rotationQ);
        }

        /// <summary>
        /// クォータニオンをオイラー角に変換する内部関数
        /// </summary>
        /// <param name="quaternion">変換するクォータニオン</param>
        DSMath::Vector3 Transform::QuaternionToEulerDegrees(const DSMath::Quaternion& quaternion)
        {
            DSMath::Matrix r = DSMath::Matrix::CreateFromQuaternion(quaternion);

            // _32 = -sin(pitch) を利用してピッチを取り出す
            float sinPitch = -r._32;
            sinPitch       = sinPitch > 1.0f ? 1.0f : (sinPitch < -1.0f ? -1.0f : sinPitch);
            float pitch    = asinf(sinPitch);

            float yaw, roll;
            if (fabsf(r._32) < 0.9999f)
            {
                // 通常ケース
                yaw  = atan2f(r._31, r._33);
                roll = atan2f(r._12, r._22);
            }
            else
            {
                // ジンバルロック (pitch ≒ ±90°)：roll を 0 に固定して yaw に統合
                yaw  = atan2f(-r._13, r._11);
                roll = 0.0f;
            }

            return DSMath::Vector3(DirectX::XMConvertToDegrees(pitch),
                                   DirectX::XMConvertToDegrees(yaw),
                                   DirectX::XMConvertToDegrees(roll));
        }
    }  // namespace Component
}  // namespace Game