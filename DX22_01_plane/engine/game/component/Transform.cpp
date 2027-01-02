//インクルード=================================================
#include "Transform.h"

#include "Engine/Common/Math/MathTypes.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="owner">所属するゲームオブジェクト</param>
        Transform::Transform(Game::Object::GameObject& owner) :
            Component(owner),
            m_position(0.0f, 0.0f, 0.0f),
            m_scale(1.0f, 1.0f, 1.0f),
            m_rotationQ(Common::Math::Quaternion::Identity),
            m_rotationEuler(0.0f, 0.0f, 0.0f)
        {}

        /// <summary>
        /// 値を指定するコンストラクタ
        /// </summary>
        /// <param name="owner">所属するゲームオブジェクト</param>
        /// <param name="position">設定する座標</param>
        /// <param name="scale">設定する大きさ</param>
        /// <param name="rotation">設定する角度</param>
        Transform::Transform(Game::Object::GameObject& owner,
                             const Common::Math::Vector3& position,
                             const Common::Math::Vector3& scale,
                             const Common::Math::Vector3& rotation) :
            Component(owner),
            m_position(position),
            m_scale(scale),
            m_rotationQ(Common::Math::Quaternion::Identity),
            m_rotationEuler(0.0f, 0.0f, 0.0f)
        {
            SetRotation(rotation);
        }

        /// <summary>
        /// 与えられた引数の移動量を元に移動させる
        /// </summary>
        /// <param name="moveValue">移動量</param>
        void Transform::Translate(const Common::Math::Vector3& moveValue)
        {
            // 与えられた引数の移動量に応じて座標を移動させる
            m_position += moveValue;
        }

        /// <summary>
        /// 与えられた引数の回転量を元に回転させる（ワールド空間を基準）
        /// </summary>
        /// <param name="axis">回転軸</param>
        /// <param name="angleDegree">回転角度</param>
        void Transform::RotateWorld(const Common::Math::Vector3& axis, float angleDegree)
        {
            float radian               = DirectX::XMConvertToRadians(angleDegree);
            Common::Math::Quaternion q = Common::Math::Quaternion::CreateFromAxisAngle(axis, radian);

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
        void Transform::RotateLocal(const Common::Math::Vector3& axis, float angleDegree)
        {
            float radian               = DirectX::XMConvertToRadians(angleDegree);
            Common::Math::Quaternion q = Common::Math::Quaternion::CreateFromAxisAngle(axis, radian);

            // 現在の回転の「前」に適用
            m_rotationQ = q * m_rotationQ;
            m_rotationQ.Normalize();
            m_rotationEuler = Math::QuaternionToEulerDegrees(m_rotationQ);
        }

        /// <summary>
        /// ワールド行列を生成する内部関数
        /// </summary>
        /// <returns>ワールド行列</returns>
        Common::Math::Matrix Transform::CreateWorldMatrix() const
        {
            // SRT情報作成
            Common::Math::Matrix r = Common::Math::Matrix::CreateFromQuaternion(m_rotationQ);
            Common::Math::Matrix t = Common::Math::Matrix::CreateTranslation(m_position.x, m_position.y, m_position.z);
            Common::Math::Matrix s = Common::Math::Matrix::CreateScale(m_scale.x, m_scale.y, m_scale.z);

            return (s * r * t);
        }
    }  // namespace Component
}  // namespace Game