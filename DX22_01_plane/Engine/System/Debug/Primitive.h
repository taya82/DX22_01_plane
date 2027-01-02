#pragma once

#include <Windows.h>

#include <memory>

#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Graphics/Data/DefaultVertex.h"

namespace Graphics
{
    namespace Resources
    {
        class MeshBuffer;
    }

    namespace Assets
    {
        class Shader;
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
        class Primitive
        {
        public:
            Primitive() = delete;

            static void Init();
            static void Uninit();

            static void SetVertexShader(std::shared_ptr<const Graphics::Assets::Shader> vs);
            static void SetPixelShader(std::shared_ptr<const Graphics::Assets::Shader> ps);
            static void SetColor(const Common::Math::Color& color);
            static void SetWorldMatrix(const Common::Math::Matrix& world);

            static void AddLine(const Common::Math::Vector3& start, const Common::Math::Vector3& end);
            static void AddLine(const Common::Math::Vector3& startPos,
                                const Common::Math::Color& startColor,
                                const Common::Math::Vector3& endPos,
                                const Common::Math::Color& endColor);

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
                std::shared_ptr<const Graphics::Assets::Shader> pVS;
                std::shared_ptr<const Graphics::Assets::Shader> pPS;
                Common::Math::Color color;
                Common::Math::Matrix world;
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