#pragma once

#include <Windows.h>

#include <SimpleMath.h>
#include <memory>
#include <mutex>

#include "engine/DefaultVertex.h"

namespace Graphics
{
    namespace Resources
    {
        class MeshBuffer;
    }

    namespace Assets
    {
        class ShaderAsset;
        class Material;
    }  // namespace Assets
}  // namespace Graphics

namespace System
{
    namespace Debug
    {
        /// <summary>
        /// デバッグ用のプリミティブを描画するためのクラス
        /// </summary>
        class DebugPrimitive
        {
        public:
            DebugPrimitive() = delete;

            static void Init();
            static void Uninit();

            static void SetVertexShader(std::shared_ptr<const Graphics::Assets::ShaderAsset> vs);
            static void SetPixelShader(std::shared_ptr<const Graphics::Assets::ShaderAsset> ps);
            static void SetColor(const DirectX::SimpleMath::Color& color);
            static void SetWorldMatrix(const DirectX::SimpleMath::Matrix& world);

            static void AddLine(const DirectX::SimpleMath::Vector3& start, const DirectX::SimpleMath::Vector3& end);
            static void AddLine(const DirectX::SimpleMath::Vector3& startPos,
                                const DirectX::SimpleMath::Color& startColor,
                                const DirectX::SimpleMath::Vector3& endPos,
                                const DirectX::SimpleMath::Color& endColor);

            static void DrawLines();
            static void DrawBox();
            static void DrawSphere();
            static void DrawWireBox(bool depthEnable = true);
            static void DrawWireSphere(bool depthEnable = true);

            /// <summary>
            /// X軸を車軸とするワイヤーホイールを描画する（半径1、幅1、原点中心）
            /// SetWorldMatrixで幅・半径・半径のスケールと姿勢・位置を指定する
            /// </summary>
            /// <param name="depthEnable">深度テストを有効にするか</param>
            static void DrawWireWheel(bool depthEnable = true);

        private:
            struct Data
            {
                static const int LineNum = 10000 * 2;  // 1直線につき、2頂点
                std::shared_ptr<const Graphics::Assets::ShaderAsset> pVS;
                std::shared_ptr<const Graphics::Assets::ShaderAsset> pPS;
                DirectX::SimpleMath::Color color;
                DirectX::SimpleMath::Matrix world;
                std::shared_ptr<Graphics::Assets::Material> pMtrl;
                Graphics::Data::DefaultVertex lineVtx[LineNum];
                UINT lineIndex = 0;
                std::shared_ptr<Graphics::Resources::MeshBuffer> pLineMesh;
                std::shared_ptr<Graphics::Resources::MeshBuffer> pBoxMesh;
                std::shared_ptr<Graphics::Resources::MeshBuffer> pSphereMesh;
                std::shared_ptr<Graphics::Resources::MeshBuffer> pWireBoxMesh;
                std::shared_ptr<Graphics::Resources::MeshBuffer> pWireSphereMesh;
                std::shared_ptr<Graphics::Resources::MeshBuffer> pWireWheelMesh;
            };

        private:
            static inline Data s_data;

            static inline std::mutex s_mutex;

        private:
            static void MakeLine();
            static void MakeBox();
            static void MakeSphere();
            static void MakeWireBox();
            static void MakeWireSphere();
            static void MakeWireWheel();
        };
    }  // namespace Debug
}  // namespace System