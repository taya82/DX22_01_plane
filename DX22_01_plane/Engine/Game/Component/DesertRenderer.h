#pragma once

#include <d3d11.h>

#include <map>
#include <my/observer_ptr.h>
#include <wrl/client.h>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Common/TypeInfoMacro.h"
#include "MeshRenderer.h"
#include "TireTrackSystem.h"

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// 記録されたタイヤ跡をテクスチャへ転送し、砂地に描画する。
        /// </summary>
        class DesertRenderer final : public MeshRenderer
        {
            TYPE_INFO(DesertRenderer, &MeshRenderer::s_typeInfo);

        public:
            DesertRenderer(Game::Object::GameObject& owner, my::observer_ptr<TireTrackSystem> trackSystem);

            void Draw(const System::Scene::RenderCamera& camera) override;

        private:
            const my::observer_ptr<TireTrackSystem> m_pTrackSystem;

            // タイヤ跡のテクスチャ配列と、区画座標から配列の層を引く索引。
            UINT m_capacity = 0;
            std::map<TireTrackSystem::TileKey, int> m_slices;
            Common::Math::Vector4 m_trackBounds {};  // 記録区画の全体を囲むテクセル座標の範囲
            Microsoft::WRL::ComPtr<ID3D11Texture2D> m_texture;
            Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_view;
            Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_directory;

        private:
            [[nodiscard]] bool Upload();
            [[nodiscard]] bool EnsureCapacity(UINT tileCount);
            [[nodiscard]] bool UpdateDirectory();
        };
    }  // namespace Component
}  // namespace Game
