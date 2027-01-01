//インクルード=================================================
#include "CarLight.h"

#include <SimpleMath.h>
#include <array>
#include <string_view>

#include "Engine/Game/Object/Car.h"
#include "Engine/Game/State/CarDriveTypes.h"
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
        /// 車両とレンダラーを取得し、点灯用のマテリアルを作成する。
        /// </summary>
        void CarLight::OnAwake()
        {
            if (!m_owner->GetTypeInfo().is_derived_from(Game::Object::Car::s_typeInfo))
            {
                return;
            }

            m_pCar          = static_cast<const Game::Object::Car*>(m_owner.get());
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
        /// 無効中にモデルや走行状態が変わった場合も、現在の車体に点灯状態を反映する。
        /// </summary>
        void CarLight::OnEnable()
        {
            RefreshModelNodes();
        }

        /// <summary>
        /// 無効化時にテールランプを元のマテリアルに戻す。
        /// </summary>
        void CarLight::OnDisable()
        {
            ResetTailLamps();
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
            m_pCar.reset();
            CarComponent::OnDestroy();
        }

        /// <summary>
        /// 車両の走行状態が更新された後、点灯状態が変わったときだけマテリアルを更新する。
        /// </summary>
        void CarLight::FixedUpdate()
        {
            const auto state = ResolveLampState();
            if (state != m_lampState)
            {
                UpdateTailLamps(state);
            }
        }

        /// <summary>
        /// 再配置時に制動灯と後退灯を消灯する。
        /// </summary>
        void CarLight::OnVehicleReset()
        {
            ResetTailLamps();
        }

        /// <summary>
        /// 車体モデルの変更に合わせてテールランプの参照を更新する。
        /// </summary>
        void CarLight::OnVehicleModelChanged()
        {
            RefreshModelNodes();
        }

        /// <summary>
        /// 現在の車体モデルから左右のテールランプのノードを取得し、点灯状態を再適用する。
        /// </summary>
        void CarLight::RefreshModelNodes()
        {
            m_tailLampNodeIndices.clear();
            if (!m_pMeshRenderer || !IsActiveInHierarchy())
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

            UpdateTailLamps(ResolveLampState());
        }

        /// <summary>
        /// 点灯している場合だけ元のマテリアルに戻す。
        /// </summary>
        void CarLight::ResetTailLamps()
        {
            if (m_lampState != LampState::Off)
            {
                UpdateTailLamps(LampState::Off);
            }
        }

        /// <summary>
        /// 制動中は入力方向を区別し、前進中に後退入力で減速するときだけブレーキランプを点灯する。
        /// </summary>
        /// <returns>走行状態と入力方向に応じた点灯状態</returns>
        CarLight::LampState CarLight::ResolveLampState() const
        {
            if (!m_pCar)
            {
                return LampState::Off;
            }

            const auto state = m_pCar->GetDriveState();
            if (state == State::DriveState::Braking && m_pCar->GetDriveInput() == State::DriveInput::Reverse)
            {
                return LampState::Brake;
            }
            return state == State::DriveState::Reverse ? LampState::Reverse : LampState::Off;
        }

        /// <summary>
        /// 制動時は赤、後退時は白で点灯し、消灯時は元のマテリアルに戻す。
        /// </summary>
        /// <param name="state">テールランプの点灯状態</param>
        void CarLight::UpdateTailLamps(LampState state)
        {
            if (!m_pMeshRenderer || !m_tailLampMaterial)
            {
                return;
            }

            m_lampState    = state;
            const bool lit = state != LampState::Off;
            if (lit)
            {
                m_tailLampMaterial->SetEmission(state == LampState::Brake ? BRAKE_LAMP_COLOR : REVERSE_LAMP_COLOR);
            }

            for (const auto nodeIndex : m_tailLampNodeIndices)
            {
                m_pMeshRenderer->SetNodeMaterial(nodeIndex, lit ? m_tailLampMaterial : nullptr);
            }
        }
    }  // namespace Component
}  // namespace Game
