#pragma once

#include "Component.h"
#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "Engine/Game/Math/RotationConversion.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 座標、サイズ、回転の情報を付与するコンポーネント
        /// </summary>
        class Transform : public Component
        {
            TYPE_INFO(Transform, &Component::s_typeInfo);

        public:
            Transform(Game::Object::GameObject& owner);
            Transform(Game::Object::GameObject& owner,
                      const Common::Math::Vector3& position,
                      const Common::Math::Vector3& scale,
                      const Common::Math::Vector3& rotation);

            // 移動させる
            void Translate(const Common::Math::Vector3& moveValue);

            // 回転させる
            void RotateWorld(const Common::Math::Vector3& axis, float angleDegree);
            void RotateLocal(const Common::Math::Vector3& axis, float angleDegree);

        public:
            // --- ゲッター ---

            [[nodiscard]] auto GetPosition() const -> Common::Math::Vector3
            {
                return m_position;
            }

            [[nodiscard]] auto GetScale() const -> Common::Math::Vector3
            {
                return m_scale;
            }

            [[nodiscard]] auto GetRotation() const -> Common::Math::Vector3
            {
                return m_rotationEuler;
            }

            [[nodiscard]] auto GetRotationQuaternion() const -> Common::Math::Quaternion
            {
                return m_rotationQ;
            }

            [[nodiscard]] auto GetRight() const -> Common::Math::Vector3
            {
                // クォータニオンを元に右方向ベクトル（UnitX）を回転させる
                return Common::Math::Vector3::Transform(Common::Math::Vector3::UnitX, m_rotationQ);
            }

            [[nodiscard]] auto GetUp() const -> Common::Math::Vector3
            {
                // クォータニオンを元に上方向ベクトル（UnitY）を回転させる
                return Common::Math::Vector3::Transform(Common::Math::Vector3::UnitY, m_rotationQ);
            }

            [[nodiscard]] auto GetForward() const -> Common::Math::Vector3
            {
                // クォータニオンを元に前方ベクトル（UnitZ）を回転させる
                return Common::Math::Vector3::Transform(Common::Math::Vector3::UnitZ, m_rotationQ);
            }

            [[nodiscard]] auto GetWorldMatrix(bool isTransposed = false) const -> Common::Math::Matrix
            {
                return isTransposed ? CreateWorldMatrix().Transpose() : CreateWorldMatrix();
            }

            // --- セッター ---

            void SetPosition(const Common::Math::Vector3& newPosition)
            {
                m_position = newPosition;
            }
            void SetPosition(float x, float y, float z)
            {
                SetPosition({x, y, z});
            }

            void SetScale(const Common::Math::Vector3& newScale)
            {
                m_scale = newScale;
            }
            void SetScale(float x, float y, float z)
            {
                SetScale({x, y, z});
            }

            void SetRotation(const Common::Math::Vector3& eulerDegrees)
            {
                m_rotationEuler = eulerDegrees;
                m_rotationQ     = Math::EulerDegreesToQuaternion(m_rotationEuler);
            }
            void SetRotation(const Common::Math::Quaternion& rotation)
            {
                rotation.Normalize(m_rotationQ);
                m_rotationEuler = Math::QuaternionToEulerDegrees(m_rotationQ);
            }
            void SetRotation(float x, float y, float z)
            {
                SetRotation({x, y, z});
            }

        private:
            //座標
            Common::Math::Vector3 m_position;
            //大きさ
            Common::Math::Vector3 m_scale;
            //角度
            Common::Math::Quaternion m_rotationQ;   // 計算用（マスター）
            Common::Math::Vector3 m_rotationEuler;  // 管理・取得用（度数法）

        private:
            Common::Math::Matrix CreateWorldMatrix() const;
        };
    }  // namespace Component
}  // namespace Game