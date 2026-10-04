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
        /// <param name="scene">所属するシーン</param>
        Transform::Transform(my::observer_ptr<Scene::GameScene> scene) :
            Component(scene),
            m_position(0.0f, 0.0f, 0.0f),
            m_scale(1.0f, 1.0f, 1.0f),
            m_rotationQ(DSMath::Quaternion::Identity),
            m_rotationEuler(0.0f, 0.0f, 0.0f)
        {}

        /// <summary>
        /// 値を指定するコンストラクタ
        /// </summary>
        /// <param name="scene">所属するシーン</param>
        /// <param name="position">設定する座標</param>
        /// <param name="scale">設定する大きさ</param>
        /// <param name="rotation">設定する角度</param>
        Transform::Transform(my::observer_ptr<Scene::GameScene> scene,
                             const DSMath::Vector3& position,
                             const DSMath::Vector3& scale,
                             const DSMath::Vector3& rotation) :
            Component(scene),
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
            m_rotationEuler = Math::QuaternionToEulerDegrees(m_rotationQ);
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
            m_rotationEuler = Math::QuaternionToEulerDegrees(m_rotationQ);
        }

        /// <summary>
        /// ワールド行列を生成する内部関数
        /// </summary>
        /// <returns>ワールド行列</returns>
        DSMath::Matrix Transform::CreateWorldMatrix() const
        {
            // SRT情報作成
            DSMath::Matrix r = DSMath::Matrix::CreateFromQuaternion(m_rotationQ);
            DSMath::Matrix t = DSMath::Matrix::CreateTranslation(m_position.x, m_position.y, m_position.z);
            DSMath::Matrix s = DSMath::Matrix::CreateScale(m_scale.x, m_scale.y, m_scale.z);

            return (s * r * t);
        }
    }  // namespace Component
}  // namespace Game