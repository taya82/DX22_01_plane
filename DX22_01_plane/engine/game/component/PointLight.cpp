//インクルード=================================================
#include "PointLight.h"

#include <algorithm>
#include <array>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Game/Object/GameObject.h"
#include "Engine/Graphics/Resources/BufferWriter.h"
#include "Transform.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 点光源の初期化
        /// </summary>
        void PointLight::OnAwake()
        {
            m_data.enable      = TRUE;
            m_data.range       = 10000.0f;
            m_data.position    = Common::Math::Vector4::Zero;
            m_data.diffuse     = Common::Math::Color(5.0f, 5.0f, 5.0f, 1.0f);
            m_data.attenuation = Common::Math::Vector4(1.0f, 0.01f, 0.00001f, 0.0f);

            if (m_owner)
            {
                m_pTransform = m_owner->GetTransform();
            }

            std::lock_guard lock(s_instanceMutex);
            s_instances.emplace_back(this);
        }

        /// <summary>
        /// 点光源の終了処理
        /// </summary>
        void PointLight::OnDestroy()
        {
            Deactivation();
            std::lock_guard lock(s_instanceMutex);

            std::erase_if(s_instances,
                          [this](const auto& light)
                          {
                              return light.get() == this;
                          });
            Component::OnDestroy();
        }

        /// <summary>
        /// 点光源の位置を更新して、存在している点光源を定数バッファに書き込む
        /// </summary>
        void PointLight::Update()
        {
            UpdateDataFromTransform();
            UploadAllLights();
        }

        /// <summary>
        /// トランスフォームの位置を点光源のデータに反映させる
        /// </summary>
        void PointLight::UpdateDataFromTransform()
        {
            if (!m_pTransform)
            {
                return;
            }

            Common::Math::Vector3 pos = m_pTransform->GetPosition();
            m_data.position           = Common::Math::Vector4(pos.x, pos.y, pos.z, 0.0f);
        }

        /// <summary>
        /// 登録されている点光源をまとめて定数バッファに書き込む
        /// </summary>
        void PointLight::UploadAllLights()
        {
            using BufferWriter = Graphics::Resources::BufferWriter;

            std::array<Data, MAX_POINT_LIGHTS> pointLights {};
            size_t count = 0;

            {
                std::lock_guard lock(s_instanceMutex);

                for (const auto& light : s_instances)
                {
                    if (!light || !light->IsActive())
                    {
                        continue;
                    }

                    if (count >= pointLights.size())
                    {
                        break;
                    }

                    pointLights[count++] = light->m_data;
                }
            }

            BufferWriter::WriteBuffer("PointLightBuffer", pointLights);
        }
    }  // namespace Component
}  // namespace Game
