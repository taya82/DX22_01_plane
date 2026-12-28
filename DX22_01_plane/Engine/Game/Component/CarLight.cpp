//インクルード=================================================
#include "CarLight.h"

#include <SimpleMath.h>
#include <array>
#include <string_view>

#include "Engine/Game/Object/GameObject.h"
#include "Engine/Graphics/Assets/Material.h"
#include "MeshRenderer.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        namespace
        {
            // テールランプのノードと走行状態ごとの発光色
            constexpr std::array<std::string_view, 2> TAIL_LAMP_NODE_NAMES = {"obj_121", "obj_125"};
            constexpr DSMath::Vector4 BRAKE_LAMP_COLOR {1.0f, 0.0f, 0.0f, 1.0f};
            constexpr DSMath::Vector4 REVERSE_LAMP_COLOR {1.0f, 1.0f, 1.0f, 1.0f};
        }  // namespace

        /// <summary>
        /// 車体のレンダラーを取得し、点灯用のマテリアルを作成する。
        /// </summary>
        void CarLight::OnAwake()
        {
            m_pMeshRenderer = m_owner->FindComponent<MeshRenderer>();

            // 後退時にレンズの赤みが残らないように、点灯中は発光色でランプの色を決める。
            Graphics::Assets::Material::Data data {};
            data.ambient   = DSMath::Color(0.0f, 0.0f, 0.0f, 1.0f);
            data.diffuse   = DSMath::Color(0.0f, 0.0f, 0.0f, 1.0f);
            data.specular  = DSMath::Color(0.2f, 0.2f, 0.2f, 1.0f);
            data.shininess = 32.0f;

            m_tailLampMaterial = std::make_shared<Graphics::Assets::Material>();
            if (!m_tailLampMaterial->Create(data))
            {
                m_tailLampMaterial.reset();
            }
        }

        /// <summary>
        /// テールランプのマテリアルと車体モデルへの参照を解放する。
        /// </summary>
        void CarLight::OnDestroy()
        {
            Deactivation();
            m_tailLampMaterial.reset();
            m_tailLampNodeIndices.clear();
            m_pMeshRenderer.reset();
            Component::OnDestroy();
        }

        /// <summary>
        /// 現在の車体モデルから左右のテールランプのノードを取得する。
        /// </summary>
        void CarLight::RefreshModelNodes()
        {
            m_tailLampNodeIndices.clear();
            if (!m_pMeshRenderer)
            {
                return;
            }

            for (const auto name : TAIL_LAMP_NODE_NAMES)
            {
                if (const auto nodeIndex = m_pMeshRenderer->FindNodeIndex(name))
                {
                    m_tailLampNodeIndices.emplace_back(*nodeIndex);
                }
            }
        }

        /// <summary>
        /// ブレーキ入力による制動時は赤、後退時は白でテールランプを点灯し、それ以外は元のマテリアルに戻す。
        /// </summary>
        /// <param name="state">現在の走行状態</param>
        /// <param name="input">前進・後退の入力方向</param>
        void CarLight::UpdateTailLamps(State::CarDriveState::State state, State::CarDriveState::Input input)
        {
            if (!m_pMeshRenderer || !m_tailLampMaterial)
            {
                return;
            }

            using DriveState     = State::CarDriveState::State;
            const bool brakeLamp = state == DriveState::Braking && input == State::CarDriveState::Input::Reverse;
            const bool lit       = brakeLamp || state == DriveState::Reverse;
            if (lit)
            {
                m_tailLampMaterial->SetEmission(brakeLamp ? BRAKE_LAMP_COLOR : REVERSE_LAMP_COLOR);
            }

            for (const auto nodeIndex : m_tailLampNodeIndices)
            {
                m_pMeshRenderer->SetNodeMaterial(nodeIndex, lit ? m_tailLampMaterial : nullptr);
            }
        }
    }  // namespace Component
}  // namespace Game
