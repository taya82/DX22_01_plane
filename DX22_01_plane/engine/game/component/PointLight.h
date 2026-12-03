#pragma once

#include <SimpleMath.h>
#include <array>
#include <cstddef>
#include <mutex>
#include <my/observer_ptr.h>
#include <vector>
#include <wrl/client.h>

#include "Component.h"
#include "Engine/Common/TypeInfoMacro.h"

namespace Game
{
    namespace Component
    {
        class Transform;

        /// <summary>
        /// 点光源を表すコンポーネント
        /// </summary>
        class PointLight : public Component
        {
            TYPE_INFO(PointLight, &Component::s_typeInfo);

        public:
            explicit PointLight(Game::Object::GameObject& owner) :
                Component(owner)
            {}

            static constexpr size_t MAX_POINT_LIGHTS = 10;

            /*
            * 概要：定数バッファに送る点光源のデータ構造
            */
            struct Data
            {
                BOOL enable = FALSE;                       // 点光源を使うか否かのフラグ
                float range = 0.0f;                        // 光が届く最大距離
                BOOL dummy[2];                             // 16バイトアライメント調整用
                DirectX::SimpleMath::Vector4 position;     // 点光源の位置 (ワールド座標)
                DirectX::SimpleMath::Color diffuse;        // 光の色と強さ
                DirectX::SimpleMath::Vector4 attenuation;  // 減衰係数 (x:一定項, y:一次項, z:二次項, w:未使用)
            };

        public:
            void Update() override;

        public:
            // ---- セッター ----

            void SetData(const Data& data)
            {
                m_data = data;
            }

        protected:
            void OnAwake() override;
            void OnDestroy() override;

        private:
            Data m_data;

            // トランスフォーム
            my::observer_ptr<Transform> m_pTransform;

            static inline std::vector<my::observer_ptr<PointLight>> s_instances;
            static inline std::mutex s_instanceMutex;

        private:
            void UpdateDataFromTransform();
            static void UploadAllLights();
        };
    }  // namespace Component
}  // namespace Game
