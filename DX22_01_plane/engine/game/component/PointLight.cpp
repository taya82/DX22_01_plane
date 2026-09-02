//インクルード=================================================
#include "PointLight.h"

#include <algorithm>
#include <array>

#include "Transform.h"
#include "engine/BufferWriter.h"
#include "engine/game/object/GameObject.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 点光源の初期化
        /// </summary>
        void PointLight::Initialize()
        {
            m_data.enable      = TRUE;
            m_data.range       = 10000.0f;
            m_data.position    = DSMath::Vector4::Zero;
            m_data.diffuse     = DSMath::Color(5.0f, 5.0f, 5.0f, 1.0f);
            m_data.attenuation = DSMath::Vector4(1.0f, 0.01f, 0.00001f, 0.0f);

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
        void PointLight::Finalize()
        {
            std::lock_guard lock(s_instanceMutex);

            std::erase_if(s_instances,
                          [this](const auto& light)
                          {
                              return light.get() == this;
                          });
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

            DSMath::Vector3 pos = m_pTransform->GetPosition();
            m_data.position     = DSMath::Vector4(pos.x, pos.y, pos.z, 0.0f);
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

        /// <summary>
        /// 点光源の位置を設定する
        /// </summary>
        /// <param name="position">新しい位置</param>
        void PointLight::SetPosition(const DSMath::Vector3& position)
        {
            if (m_pTransform)
            {
                m_pTransform->SetPosition(position);
            }
            else
            {
                m_data.position = DSMath::Vector4(position.x, position.y, position.z, 0.0f);
            }
        }
    }  // namespace Component
}  // namespace Game
