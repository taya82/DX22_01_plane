#pragma once

#include <SimpleMath.h>
#include <array>
#include <cstddef>
#include <mutex>
#include <my/observer_ptr.h>
#include <vector>
#include <wrl/client.h>

#include "Component.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 点光源を表すコンポーネント
        /// </summary>
        class DirectionalLight : public Component
        {
        public:
            /*
            * 概要：定数バッファに送る点光源のデータ構造
            */
            struct Data
            {
                BOOL enable = FALSE;                     // 光を使うか否かのフラグ
                BOOL dummy[3];                           // 16バイトアライメント調整用
                DirectX::SimpleMath::Vector4 direction;  // 平行光源の方向
                DirectX::SimpleMath::Color diffuse;      // 平行光源の強さ
                DirectX::SimpleMath::Color ambient;      // 環境光の強さと色
            };

        private:
            Data m_data;

        public:
            // クラスごとの型情報
            static inline const my::type_info s_typeInfo {&Component::s_typeInfo};

        public:
            void Initialize() override;
            
            void Update() override;

        public:
            // --- ゲッター ---

            [[nodiscard]] auto typeInfo() const -> const my::type_info& override
            {
                return DirectionalLight::s_typeInfo;
            }

            // ---- セッター ----

            void SetData(const Data& data)
            {
                m_data = data;
            }
        };
    }  // namespace Component
}  // namespace Game
