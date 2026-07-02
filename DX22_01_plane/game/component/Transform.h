#pragma once

#include <SimpleMath.h>
#include <my/type_info.h>

#include "Component.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 座標、サイズ、回転の情報を付与するコンポーネント
        /// </summary>
        class Transform : public Component
        {
        private:
            //座標
            DirectX::SimpleMath::Vector3 m_position;
            //大きさ
            DirectX::SimpleMath::Vector3 m_scale;
            //角度
            DirectX::SimpleMath::Quaternion m_rotationQ;   // 計算用（マスター）
            DirectX::SimpleMath::Vector3 m_rotationEuler;  // 管理・取得用（度数法）

        private:
            // クォータニオンをオイラー角（度数法）に変換する
            static DirectX::SimpleMath::Vector3 QuaternionToEulerDegrees(
                const DirectX::SimpleMath::Quaternion& quaternion);

        public:
            // クラスごとの型情報
            static inline const my::type_info s_typeInfo {&Component::s_typeInfo};

        public:
            Transform();
            Transform(const DirectX::SimpleMath::Vector3& position,
                      const DirectX::SimpleMath::Vector3& scale,
                      const DirectX::SimpleMath::Vector3& rotation);

            // 移動させる
            void Translate(const DirectX::SimpleMath::Vector3& moveValue);

            // 回転させる
            void RotateWorld(const DirectX::SimpleMath::Vector3& axis, float angleDegree);
            void RotateLocal(const DirectX::SimpleMath::Vector3& axis, float angleDegree);

        public:
            // --- ゲッター ---

            [[nodiscard]] auto typeInfo() const -> const my::type_info& override
            {
                return Transform::s_typeInfo;
            }

            [[nodiscard]] auto position() const -> DirectX::SimpleMath::Vector3
            {
                return m_position;
            }

            [[nodiscard]] auto scale() const -> DirectX::SimpleMath::Vector3
            {
                return m_scale;
            }

            [[nodiscard]] auto rotation() const -> DirectX::SimpleMath::Vector3
            {
                return m_rotationEuler;
            }

            [[nodiscard]] auto rotationQuaternion() const -> DirectX::SimpleMath::Quaternion
            {
                return m_rotationQ;
            }

            [[nodiscard]] auto right() const -> DirectX::SimpleMath::Vector3
            {
                // クォータニオンを元に右方向ベクトル（UnitX）を回転させる
                return DirectX::SimpleMath::Vector3::Transform(DirectX::SimpleMath::Vector3::UnitX, m_rotationQ);
            }

            [[nodiscard]] auto up() const -> DirectX::SimpleMath::Vector3
            {
                // クォータニオンを元に上方向ベクトル（UnitY）を回転させる
                return DirectX::SimpleMath::Vector3::Transform(DirectX::SimpleMath::Vector3::UnitY, m_rotationQ);
            }

            [[nodiscard]] auto forward() const -> DirectX::SimpleMath::Vector3
            {
                // クォータニオンを元に前方ベクトル（UnitZ）を回転させる
                return DirectX::SimpleMath::Vector3::Transform(DirectX::SimpleMath::Vector3::UnitZ, m_rotationQ);
            }

            // --- ヘルパーゲッター ---

            [[nodiscard]] auto worldMatrix(bool isTransposed = false) const -> DirectX::SimpleMath::Matrix;

            // --- セッター ---

            void SetPosition(const DirectX::SimpleMath::Vector3& newPosition)
            {
                m_position = newPosition;
            }
            void SetPosition(float x, float y, float z)
            {
                SetPosition({x, y, z});
            }

            void SetScale(const DirectX::SimpleMath::Vector3& newScale)
            {
                m_scale = newScale;
            }
            void SetScale(float x, float y, float z)
            {
                SetScale({x, y, z});
            }

            void SetRotation(const DirectX::SimpleMath::Vector3& eulerDegrees)
            {
                m_rotationEuler = eulerDegrees;
                m_rotationQ     = DirectX::SimpleMath::Quaternion::CreateFromYawPitchRoll(
                    DirectX::XMConvertToRadians(eulerDegrees.y),  // yaw
                    DirectX::XMConvertToRadians(eulerDegrees.x),  // pitch
                    DirectX::XMConvertToRadians(eulerDegrees.z)   // roll
                );
            }
            void SetRotation(const DirectX::SimpleMath::Quaternion& rotation)
            {
                m_rotationQ = rotation;
                m_rotationQ.Normalize();
                m_rotationEuler = QuaternionToEulerDegrees(m_rotationQ);
            }
            void SetRotation(float x, float y, float z)
            {
                SetRotation({x, y, z});
            }
        };
    }  // namespace Component
}  // namespace Game